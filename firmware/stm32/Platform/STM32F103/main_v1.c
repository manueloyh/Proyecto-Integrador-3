#include "board.h"
#include "app_tasks.h"
/* Startup initializes data/bss; libc initializes constructor arrays, no OS CRT. */
void _init(void) {}
int main(void) {
    if (!shb_board_init())
        shb_board_panic(4);
    shb_tasks_start();
    return 0;
}
void HardFault_Handler(void) {
    shb_board_panic(5);
}
void MemManage_Handler(void) {
    shb_board_panic(6);
}
void BusFault_Handler(void) {
    shb_board_panic(7);
}
void UsageFault_Handler(void) {
    shb_board_panic(8);
}
