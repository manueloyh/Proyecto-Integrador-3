# Fragmento PA8 transcrito del Word

Original conservado con hash. Modo ráfagas; falta configuración completa. No aplicado ni ejecutado.

```c
#define DALI_PRUEBA_CONTINUA  0  // 0: rafagas; 1: continua

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_TIM1_Init();

    // Arrancar en reposo: PA8 alto.
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 1000);

    if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1) != HAL_OK)
    {
        Error_Handler();
    }

#if DALI_PRUEBA_CONTINUA
    // 1200 Hz, 50 % de ciclo de trabajo.
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 500);
#endif

    while (1)
    {
#if !DALI_PRUEBA_CONTINUA
        // Generar la cuadrada durante unos 20 ms.
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 500);
        HAL_Delay(20);

        // Volver al reposo durante unos 980 ms.
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 1000);
        HAL_Delay(980);
#endif
    }
}
```
