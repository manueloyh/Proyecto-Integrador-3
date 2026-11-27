#include "board.h"
#include "app_tasks.h"
#include "stm32f1xx.h"
#include "p3_adc.h"
#include "FreeRTOS.h"
#include "task.h"
#include "host_pa3.h"
#include "irq_priority.h"
/* Hardware envelope reused from P3. CH4 is a compare deadline, not TI3 capture.
 * Priority-0 ISR never calls FreeRTOS. All waits below yield only Task_DALI.
 * PA8 idle HIGH; no WFI; no TIM1/TIM2 debug freeze; full SWJ retained. */
static volatile uint16_t last_activity,forward_end;
static volatile unsigned edge_count;
static volatile bool collect,overrun,tx_done,tx_error,wants_reply;
static volatile P3Edge captured[24];
static uint32_t tx_words[P3_FRAME_HALVES];
static uint16_t now_us(void) { return (uint16_t)TIM2->CNT; }
uint32_t shb_board_millis(void) { return (uint32_t)xTaskGetTickCount(); }
static uint32_t millis(void *ctx) { (void)ctx; return shb_board_millis(); }
static bool wait_ms(void *ctx,uint32_t duration) {
    (void)ctx; uint32_t start=shb_board_millis();
    while(shb_board_millis()-start<duration) vTaskDelay(1);
    return true;
}
static void release(void) {
    TIM2->DIER=TIM_DIER_CC3IE;
    TIM1->DIER=0; TIM1->CR1=0; DMA1_Channel5->CCR=0;
    GPIOA->BSRR=1u<<8; collect=false;
}
void shb_board_panic(uint32_t reason) {
    __disable_irq(); release(); shb_pa3_stop(); g_shb_rtos.panic=reason;
    for(;;) __NOP();
}
static void capture_arm(void) {
    TIM2->CCER = 0; /* Polarity selection is changed with capture disabled. */
    TIM2->SR = 0;
    NVIC_ClearPendingIRQ(TIM2_IRQn);
    TIM2->CCER = TIM_CCER_CC3E |
        ((GPIOB->IDR & (1u << 10)) ? TIM_CCER_CC3P : 0u);
}
bool shb_board_init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN |
                    RCC_APB2ENR_IOPCEN | RCC_APB2ENR_AFIOEN;
    GPIOA->BSRR = 1u << 8;
    GPIOA->CRH = (GPIOA->CRH & ~15u) | 2u; /* GPIO output HIGH first. */
    RCC->CR |= RCC_CR_HSEON;
    unsigned tries;
    for (tries = 0; !(RCC->CR & RCC_CR_HSERDY); ++tries)
        if (tries == 1000000) return false;
    /* HSE directly, all buses at 8 MHz, no PLL or ADC assumptions. */
    RCC->CFGR = RCC_CFGR_SW_HSE;
    for (tries = 0; (RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSE; ++tries)
        if (tries == 1000000) return false;
    SystemCoreClockUpdate();
    if (SystemCoreClock != 8000000u) return false;
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    RCC->AHBENR |= RCC_AHBENR_DMA1EN;
    /* Keep these timers running while CPU is halted, so DMA releases PA8. */
    DBGMCU->CR &= ~(DBGMCU_CR_DBG_TIM1_STOP | DBGMCU_CR_DBG_TIM2_STOP);
    TIM1->PSC = 7;
    TIM1->ARR = 416; /* 417 us, +0.08% relative to 416.667 us nominal. */
    TIM1->EGR = TIM_EGR_UG;
    TIM2->PSC = 7;
    TIM2->ARR = 0xffff;
    TIM2->EGR = TIM_EGR_UG;
    /* Keep full SWJ (JTAG + SWD), as in the working Obligatorio project.
     * Partial remap 2 puts CH3 on PB10, without using JTAG pins. */
    /* SWJ_CFG is write-only: never propagate its undefined readback. */
    AFIO->MAPR = (AFIO->MAPR & ~(AFIO_MAPR_TIM2_REMAP | AFIO_MAPR_SWJ_CFG)) |
                 AFIO_MAPR_TIM2_REMAP_PARTIALREMAP2 | AFIO_MAPR_SWJ_CFG_RESET;
    GPIOB->BSRR = 1u << 10;
    GPIOB->CRH = (GPIOB->CRH & ~(15u << 8)) | (8u << 8); /* RX pull-up. */
    TIM2->CCMR2 = TIM_CCMR2_CC3S_0; /* CH3 direct TI3; CH4 output compare, pin disabled. */
    capture_arm();
    TIM2->DIER = TIM_DIER_CC3IE;
    TIM2->CR1 = TIM_CR1_CEN;
    shb_nvic_set_priority(TIM2_IRQn, SHB_IRQ_DALI_PRIORITY);
    NVIC_EnableIRQ(TIM2_IRQn);
    GPIOC->BSRR = 1u << 13;
    GPIOC->CRH = (GPIOC->CRH & ~(15u << 20)) | (2u << 20);
    last_activity = now_us();
    /* External PCB pull-ups; PA0/PA1 floating inputs, not analog. */
    GPIOA->CRL = (GPIOA->CRL & ~255u) | 0x44u;
    p3_adc_init(0);
    return shb_pa3_init(SystemCoreClock);
}

static void edge(uint16_t us,uint8_t high) {
    last_activity=us;
    if(!collect) return;
    if(edge_count>=24) { overrun=true; return; }
    captured[edge_count].us=us; captured[edge_count].high=high; ++edge_count;
}
void TIM2_IRQHandler(void) {
    if((TIM2->SR&TIM_SR_CC4IF) && (TIM2->DIER&TIM_DIER_CC4IE)) {
        TIM2->DIER=TIM_DIER_CC3IE;
        TIM1->DIER=0; TIM1->CR1=0; DMA1_Channel5->CCR=0;
        tx_error=(DMA1->ISR&DMA_ISR_TCIF5)==0 || (DMA1->ISR&DMA_ISR_TEIF5)!=0;
        GPIOA->BSRR=1u<<8;
        forward_end=(uint16_t)TIM2->CCR4;
        edge_count=0; overrun=false;
        capture_arm(); /* Drop old TX echoes before enabling response collection. */
        collect=wants_reply && !tx_error;
        tx_done=true;
    }
    uint32_t status=TIM2->SR; /* Fresh flags after capture_arm, never stale TX CC3. */
    if(status&TIM_SR_CC3OF) { overrun=true; TIM2->SR=~(uint32_t)TIM_SR_CC3OF; }
    if(!(status&TIM_SR_CC3IF)) return;
    uint16_t stamp=(uint16_t)TIM2->CCR3;
    uint32_t polarity=TIM2->CCER&TIM_CCER_CC3P;
    TIM2->CCER=0; TIM2->CCER=TIM_CCER_CC3E|(polarity^TIM_CCER_CC3P);
    edge(stamp,polarity?1u:0u);
}
static P3Wire exchange(void *ctx,uint16_t word,bool response,uint8_t *answer) {
    (void)ctx; uint32_t start=shb_board_millis();
    while((GPIOB->IDR&(1u<<10)) || (uint16_t)(now_us()-last_activity)<12000u) {
        if(shb_board_millis()-start>=50u) return P3_TRANSPORT_ERROR;
        vTaskDelay(1);
    }
    release(); p3_encode(word,tx_words);
    /* PRIMASK is needed here: the timing IRQ intentionally outranks BASEPRI. */
    __disable_irq();
    edge_count=0; overrun=false; tx_done=tx_error=false; wants_reply=response;
    DMA1->IFCR=DMA_IFCR_CGIF5;
    DMA1_Channel5->CPAR=(uint32_t)(uintptr_t)&GPIOA->BSRR;
    DMA1_Channel5->CMAR=(uint32_t)(uintptr_t)tx_words;
    DMA1_Channel5->CNDTR=P3_FRAME_HALVES;
    DMA1_Channel5->CCR=DMA_CCR_DIR|DMA_CCR_MINC|DMA_CCR_MSIZE_1|DMA_CCR_PSIZE_1|DMA_CCR_PL_1|DMA_CCR_EN;
    TIM1->CNT=0; TIM1->SR=0;
    TIM2->CCR4=(uint16_t)(now_us()+(P3_FRAME_HALVES+1u)*417u);
    TIM2->SR=~(uint32_t)TIM_SR_CC4IF;
    TIM2->DIER=TIM_DIER_CC3IE|TIM_DIER_CC4IE;
    TIM1->DIER=TIM_DIER_UDE; TIM1->CR1=TIM_CR1_CEN;
    __enable_irq();
    P3Wire result=P3_SILENT;
    while(!tx_done) {
        if(shb_board_millis()-start>=80u) { result=P3_TRANSPORT_ERROR; goto done; }
        vTaskDelay(1);
    }
    if(tx_error) { result=P3_TRANSPORT_ERROR; goto done; }
    if(response) {
        while((uint16_t)(now_us()-forward_end)<24000u) {
            /* Bound the wait even if the capture counter stops advancing. */
            if(shb_board_millis()-start>=80u) { result=P3_TRANSPORT_ERROR; break; }
            if(overrun) { result=P3_CORRUPT; break; }
            unsigned count=edge_count;
            if(count) {
                uint16_t first=(uint16_t)(captured[0].us-forward_end);
                if(first<1000u || first>11000u) { result=P3_CORRUPT; break; }
                if(count>=2 && (uint16_t)(now_us()-captured[count-1].us)>=2500u) {
                    P3Edge copy[24]; __disable_irq(); count=edge_count;
                    for(unsigned i=0;i<count;++i) { copy[i].us=captured[i].us;copy[i].high=captured[i].high; }
                    __enable_irq();
                    result=p3_decode(copy,count,now_us(),answer)?P3_ANSWER:P3_CORRUPT;
                    break;
                }
            }
            vTaskDelay(1);
        }
    }
done:
    __disable_irq(); release(); __enable_irq();
    while(shb_board_millis()-start<55u) vTaskDelay(1);
    return result;
}
P3Port shb_board_dali(void) { return (P3Port){0,exchange,millis,wait_ms}; }
void shb_board_inputs(uint32_t now,bool *j1,bool *j2) {
    p3_adc_tick(&g_p3_pot,now);
    *j1=(GPIOA->IDR&1u)==0; *j2=(GPIOA->IDR&2u)==0;
}
bool shb_board_host_session(uint32_t *epoch,uint16_t *source) {
    uint32_t now=shb_board_millis();
    ShbHostSnapshot status={(uint8_t)g_shb_rtos.init_done_mask,(uint8_t)g_shb_rtos.init_failed_mask,
        3u,(g_shb_rtos.init_done_mask & ~g_shb_rtos.ready_mask) & 3u};
    shb_control_tick(&g_shb_host,now,status);
    shb_pa3_poll(now,SystemCoreClock,g_shb_rtos.ready_mask,g_shb_rtos.host_online);
    *epoch=g_shb_host.epoch; *source=g_shb_host.source;
    return shb_control_online(&g_shb_host);
}
void shb_board_host_abort(void) { shb_control_abort(&g_shb_host,SHB_HOST_TX_UNCERTAIN); }
size_t shb_board_host_read(uint8_t *bytes,size_t capacity) { return shb_control_read(&g_shb_host,bytes,capacity); }
bool shb_board_host_write(const uint8_t *bytes,size_t length) { return shb_control_write(&g_shb_host,bytes,length); }
