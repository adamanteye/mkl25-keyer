#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define main firmware_main
#include "../src/main.c"
#undef main

static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
static const char *const marks[] = {
    ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--",
    "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--..",
    "-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----."};

static void press(unsigned int key)
{
    PORTA_ISFR = key;
    PORTA_IRQHandler();
    PORTA_ISFR = 0; /* model write-one-to-clear */
    keyer_poll();
}

static void run_ms(unsigned int ms)
{
    while (ms--)
    {
        SysTick_Handler();
        keyer_poll();
    }
}

static void enter(const char *s)
{
    while (*s)
    {
        press(*s++ == '.' ? DOT_KEY : DASH_KEY);
        assert(!(GPIOE_PDOR & (1u << 3)));
        run_ms(effect_duration);
    }
    run_ms(7 * DOT_D);
}

/* Check every millisecond, including the boundaries within a dash. */
static void expect_output(int high, unsigned int ms)
{
    while (ms--)
    {
        assert(op_mode == TX_MODE);
        assert(!!(GPIOE_PDOR & (1u << 3)) == high);
        assert(!!TPM0_C4V == high);
        SysTick_Handler();
        if (ms && high)
            assert(GPIOE_PDOR & (1u << 3)); /* no release between units of a dash */
        keyer_poll();
    }
}

static void test_alphabet(void)
{
    unsigned int i;
    for (i = 0; i < sizeof alphabet - 1; i++)
    {
        enter(marks[i]);
        assert(code_count == i + 1 && codes[i] == alphabet[i]);
    }
    press(TX_KEY);
    press(DOT_KEY); /* ignore input during transmission */
    for (i = 0; i < sizeof alphabet - 1; i++)
    {
        const char *s = marks[i];
        while (*s)
        {
            expect_output(1, (*s++ == '.' ? 1 : 3) * DOT_D);
            expect_output(0, (*s ? 1 : 3) * DOT_D);
        }
    }
    assert(op_mode == DECODE_MODE && !code_count && !pending_keys);
}

static void test_invalid_input(void)
{
    assert(!morse_encode('/') && !morse_encode(':') && !morse_encode('a'));
    assert(!morse_next_index(-1, DOT) && !morse_next_index(INT_MAX, DASH));
    assert(!morse_next_index(62, DOT) && !morse_next_index(1, SPACE));
    enter("..--");
    enter("......");
    enter("----------------------------------------");
    assert(!code_count && !cursor_shift && !effect_duration);
    enter("-.-.");
    enter("--.-");
    assert(code_count == 2 && !memcmp(codes, "CQ", 2));
    press(BACKSPACE_KEY);
    press(BACKSPACE_KEY);
    assert(code_count == 1 && codes[0] == 'C');
}

static void test_full_buffer(void)
{
    unsigned int i;
    device_init();
    for (i = 0; i < sizeof codes; i++)
        enter(".");
    enter("-");
    assert(code_count == sizeof codes && codes[0] == 'E' && codes[255] == 'E');
    press(BACKSPACE_KEY);
    enter("-");
    assert(code_count == sizeof codes && codes[255] == 'T');
}

static void test_speed_change(void)
{
    device_init();
    enter("-");
    enter(".");
    press(TX_KEY);
    ADC0_RA = 0;
    ADC0_SC1A |= ADC_SC1_COCO_MASK;
    expect_output(1, 3 * 70);
    assert(DOT_D == 20);
    expect_output(0, 3 * 20);
    expect_output(1, 20);
    expect_output(0, 3 * 20);
    assert(op_mode == DECODE_MODE && !(GPIOE_PDOR & (1u << 3)));
}

int main(void)
{
    SPI0_S = 0xa0; /* SPI transmit and receive always ready */
    ticks = UINT_MAX - 10;
    keyer_init();
    assert(GPIOE_PDOR & (1u << 31)); /* OLED reset released */
    test_alphabet();
    test_invalid_input();
    test_full_buffer();
    test_speed_change();
    puts("Keyer tests passed");
    return 0;
}
