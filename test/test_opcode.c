#include "test.h"
#include "xchip8.h"

/* Test a simple add operation */
static int test_add(void) {
  struct xchip8 c;
  int ret;
  /* Simple 2 instructions program
   *
   * - LD  V0, 2
   * - ADD V0, 2
   *
   * At the end of the program V0 = 4
   * */
  uint8_t rom[] = {
    0x60,0x02,
    0x70, 0x02,
  };

  ret = xchip8_init(&c);

  TEST_ASSERT_EQ(0, ret, "initialize xchip8 should succed");

  ret = xchip8_load_rom(&c, rom, sizeof(rom));

  TEST_ASSERT_EQ(0, ret, "should load rom correctly");

  xchip8_emulate_cycle(&c);
  xchip8_emulate_cycle(&c);

  TEST_ASSERT_EQ(4, c.V[0], "at the end of the program it should be V0 = 4");

  TEST_SUCCESS();
}

int main(void) {
  TEST_SUITE("OPCode suite");

  TEST_RUN(test_add);

  TEST_REPORT();
}
