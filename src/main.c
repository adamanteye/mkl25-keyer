#include "adc.h"
#include "clk.h"
#include "derivative.h"
#include "gpio.h"
#include "morse.h"
#include "oled.h"
#include "speaker.h"

#define TX_MODE               1
#define DECODE_MODE           0
#define TX_SCROLL_BUFFER_SIZE 17 /* one extra character for pixel scrolling */

#define DOT_KEY       (1u << 1)
#define DASH_KEY      (1u << 5)
#define BACKSPACE_KEY (1u << 12)
#define TX_KEY        (1u << 14)
#define KEY_MASK      (DOT_KEY | DASH_KEY | BACKSPACE_KEY | TX_KEY)

/* Only these values cross the interrupt/main loop boundary. */
static volatile unsigned int ticks;
static volatile unsigned int effect_duration;
static volatile unsigned int pending_keys;
static volatile char op_mode;

static unsigned int DOT_D = 70;
static char codes[256];
static unsigned int code_count;
static unsigned int first_input;
static unsigned int last_input;
static unsigned int input_timeout;
static unsigned int last_backspace;
static unsigned int last_refresh;
static unsigned int last_blink;
static int cursor_result;
static unsigned int cursor_shift;

static unsigned char tx_buffer_queue[TX_SCROLL_BUFFER_SIZE];
static unsigned int tx_buffer_queue_head;

static struct
{
    unsigned int code;
    unsigned int element;
    unsigned int dot_ms;
    unsigned int units_left;
    unsigned char wave;
} tx;

static void en_tx_buffer_queue(unsigned char ch)
{
    tx_buffer_queue[tx_buffer_queue_head] = ch;
    tx_buffer_queue_head = (tx_buffer_queue_head + 1) % TX_SCROLL_BUFFER_SIZE;
}

static void wave_render(unsigned int remaining)
{
    unsigned int i;
    unsigned int offset = 8 * (tx.dot_ms - remaining) / tx.dot_ms;
    for (i = 0; i < TX_SCROLL_BUFFER_SIZE; i++)
    {
        unsigned char wave = tx_buffer_queue[(tx_buffer_queue_head + i) % TX_SCROLL_BUFFER_SIZE];
        if (i * 8 >= offset && i * 8 - offset <= 15 * 8)
            oled_w_ch(5, i * 8 - offset, wave == SPACE ? ':' : ';');
    }
}

static void statistics_update(unsigned int now)
{
    char statistics[] = "000 CHARS  0000s";
    unsigned int seconds = (now - first_input) / 1000;
    if (seconds > 9999)
        seconds = 9999;
    statistics[0] = code_count / 100 + '0';
    statistics[1] = code_count / 10 % 10 + '0';
    statistics[2] = code_count % 10 + '0';
    statistics[11] = seconds / 1000 + '0';
    statistics[12] = seconds / 100 % 10 + '0';
    statistics[13] = seconds / 10 % 10 + '0';
    statistics[14] = seconds % 10 + '0';
    oled_w_str(7, 0, statistics);
}

static void draw_code(unsigned int position, char ch)
{
    /* Wrap in the six text rows without overwriting the header. */
    oled_w_ch(2 + position / 16 % 6, position % 16 * 8, ch);
}

static void device_init(void)
{
    code_count = 0;
    cursor_shift = 0;
    cursor_result = 0;
    oled_clr();
    oled_w_str(0, 0, "EXPT CW yangzheh");
    oled_w_str(1, 0, "----------------");
    last_backspace = ticks - 400;
    last_blink = ticks;
    pending_keys = 0;
    op_mode = DECODE_MODE;
}

static void clear_input(void)
{
    unsigned int i;
    /* Include the blinking cursor and the first mark of invalid input. */
    for (i = 0; i <= cursor_shift; i++)
        draw_code(code_count + i, ' ');
    cursor_shift = 0;
    cursor_result = 0;
}

static void start_effect(unsigned char mark)
{
    GPIOC_PDOR &= ~(1u << (mark == DOT ? 12 : 13));
    speaker_set_note(mark == DOT ? SPEAKER_E0 : SPEAKER_G0);
    if (op_mode == TX_MODE)
        GPIOE_PDOR |= 1u << 3;
    /* Arm the timer last. A dash is one continuous pulse. */
    effect_duration = mark == DOT ? DOT_D : 3 * DOT_D;
}

static void stop_effect(void)
{
    speaker_set_note(SPEAKER_N0);
    GPIOC_PDOR |= (1u << 12) | (1u << 13);
    GPIOE_PDOR &= ~(1u << 3);
}

void PORTA_IRQHandler(void)
{
    /* Acknowledge falling edges even during TX or after the key was released. */
    unsigned int keys = PORTA_ISFR & KEY_MASK;
    PORTA_ISFR = keys;
    if (op_mode == DECODE_MODE && !pending_keys)
        pending_keys = keys;
}

void SysTick_Handler(void)
{
    ticks++;
    if (effect_duration && --effect_duration == 0)
        stop_effect();
}

static void input_mark(unsigned char mark, unsigned int now)
{
    if (!code_count && !cursor_shift)
        first_input = now;
    last_input = now;
    input_timeout = 7 * DOT_D;
    start_effect(mark);
    if (cursor_shift == MORSE_MAX)
    {
        /* Reject the entire overlong sequence until timeout or backspace. */
        cursor_result = 0;
        return;
    }
    cursor_result = morse_next_index(cursor_result, mark);
    draw_code(code_count + cursor_shift, mark == DOT ? '.' : '-');
    cursor_shift++;
}

static void submit_input(void)
{
    char ch = MORSE[cursor_result];
    clear_input();
    if (ch != INVALID && code_count < sizeof codes)
    {
        draw_code(code_count, ch);
        codes[code_count++] = ch;
    }
}

static void start_tx(unsigned int now)
{
    unsigned int i;
    op_mode = TX_MODE;
    clear_input();
    GPIOB_PDOR &= ~(1u << 19);
    statistics_update(now);
    for (i = 0; i < TX_SCROLL_BUFFER_SIZE; i++)
        tx_buffer_queue[i] = SPACE;
    tx_buffer_queue_head = 0;
    tx.code = 0;
    tx.element = 0;
    tx.wave = SPACE;
}

/* Start one complete mark or gap. The display advances in smaller dot units. */
static void advance_tx(void)
{
    tx.dot_ms = DOT_D;
    if (tx.wave == SPACE)
    {
        const unsigned char *code = tx.code < code_count ? morse_encode(codes[tx.code]) : 0;
        if (!code)
        {
            GPIOB_PDOR |= 1u << 19;
            device_init();
            return;
        }
        if (tx.element == 0)
            draw_code(tx.code, '|');
        tx.wave = code[tx.element++];
        if (tx.element == MORSE_MAX || code[tx.element] == INVALID)
        {
            tx.code++;
            tx.element = 0;
        }
        tx.units_left = tx.wave == DOT ? 1 : 3;
        start_effect(tx.wave);
    }
    else
    {
        /* One dot between elements, three in total between characters. */
        tx.wave = SPACE;
        tx.units_left = tx.element == 0 ? 3 : 1;
        effect_duration = tx.units_left * tx.dot_ms;
    }
    en_tx_buffer_queue(tx.wave);
}

static void poll_tx(int refresh)
{
    unsigned int remaining = effect_duration;
    if (remaining == 0)
    {
        advance_tx();
        if (op_mode != TX_MODE)
            return;
        remaining = effect_duration;
    }
    while (tx.units_left > 1 && remaining <= (tx.units_left - 1) * tx.dot_ms)
    {
        tx.units_left--;
        en_tx_buffer_queue(tx.wave);
    }
    if (refresh)
        wave_render(remaining - (tx.units_left - 1) * tx.dot_ms);
}

static void poll_decode(unsigned int now)
{
    unsigned int keys = pending_keys;
    if (keys)
        pending_keys = 0;

    if (cursor_shift && now - last_input >= input_timeout)
        submit_input();

    if ((keys & BACKSPACE_KEY) && now - last_backspace >= 400)
    {
        last_backspace = now;
        clear_input();
        if (code_count)
            draw_code(--code_count, ' ');
    }
    else if (!effect_duration)
    {
        if (keys & DOT_KEY)
            input_mark(DOT, now);
        else if (keys & DASH_KEY)
            input_mark(DASH, now);
        else if ((keys & TX_KEY) && code_count)
        {
            start_tx(now);
            advance_tx();
            return;
        }
    }

    if (now - last_blink >= 200)
    {
        last_blink = now;
        draw_code(code_count + cursor_shift, now % 400 < 200 ? '|' : '0' + cursor_shift);
    }
}

static void keyer_poll(void)
{
    unsigned int now = ticks;
    int refresh = now - last_refresh >= 30;
    if (refresh)
    {
        last_refresh = now;
        if (ADC0_SC1A & ADC_SC1_COCO_MASK)
            DOT_D = 20 + 70u * adc0_data() / 4095;
    }

    if (op_mode == TX_MODE)
        poll_tx(refresh);
    else
        poll_decode(now);
}

static void keyer_init(void)
{
    speaker_init();
    adc_init();
    oled_init();
    device_init();
    gpio_init();
    clk_init();
}

int main(void)
{
    keyer_init();
    while (1)
        keyer_poll();
}
