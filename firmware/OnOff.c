#include <p18f4550.h>
#include <stdio.h>

// ================== BITS DE CONFIGURAÇÃO ==================
#pragma config FOSC = INTOSCIO_EC
#pragma config WDT = OFF
#pragma config MCLRE = ON
#pragma config LVP = OFF
#pragma config PBADEN = OFF

// ================== HARDWARE (PLACA V4) ==================
// RB0 = LIGA (ativo em 1) | RB1 = DESLIGA (ativo em 0) | RB2 = BOIA (0 = falha)
// RC0 = LED FALHA | RC1 = LED AUTOMÁTICO | RC2 = BOMBA (CCP1 / PWM)
// AN0 = nível (saída do condicionador) | AN1 = setpoint (borne SP_SP.MIN)
#define BOTAO_LIGA          PORTBbits.RB0
#define BOTAO_DESLIGA       PORTBbits.RB1
#define boia                PORTBbits.RB2

#define led_vermelho        LATCbits.LATC0      // antes: RC5 (no PIC18F4550 o RC5 só funciona como entrada)
#define led_verde           LATCbits.LATC1

#define LCD_data            LATD
#define LCD_en              LATEbits.LATE0
#define LCD_rs              LATEbits.LATE1

// ================== CONSTANTES DO SISTEMA ==================
#define LCD_COLS            20
#define CONTAGEM_MAX_ISR    20          // 20 x 50 ms = 1 s (atualização do LCD; o ON/OFF decide a cada 50 ms)
#define TMR0_LOAD           65145       // 391 contagens x 128 us = 50 ms

// --- Calibração do sensor de nível: altura (mm) = CAL_A * V + CAL_B ---
// 25/11/2026: RV11 (zero) sem efeito na placa -> zero e escala feitos no software.
// RV12 ajustado: PT104 1,03 V -> AN0 3,06 V | 1,33 V -> 3,92 V | 1,66 V -> 4,80 V
// Tanque vazio: PT104 = 0,99 V -> AN0 = 2,93 V. Sensor: ~251 mm/V (~4 mV/mm)
// PROVISÓRIO: confirmar com 2 alturas na régua, (h1, V1) e (h2, V2), V = tensão no AN0:
//   CAL_A = (h2 - h1) / (V2 - V1)      CAL_B = h1 - CAL_A * V1
// IMPORTANTE: a conta abaixo usa 5,00 V de referência -> alimentar a placa com 5,00 V.
// 30/11/2026: calibrado com multímetro no AN0, 6 pontos da régua (10 a 110 mm, 0 = zero da régua).
// AN0: 3,15 V -> 10 mm | 3,61 V -> 50 mm | 4,27 V -> 110 mm. Ajuste linear, erro máx. 0,6 mm.
#define CAL_A               89.39f
#define CAL_B               (-272.1f)

// --- Setpoint pelo potenciômetro: 0-5 V -> 0-160 mm (não muda com a calibração do sensor) ---
#define SP_A                32.0f
#define SP_B                0.0f

#define NIVEL_MAX           150.0f      // acima disso: falha de nível crítico (160 mm = 5 V, fundo de escala)
#define NIVEL_REARME        140.0f      // abaixo disso a falha pode ser rearmada

// --- Energia: P = V^2 / R (modelo resistivo da bomba) ---
#define R_BOMBA             11.0f       // medida em 06/11/2026: 23,9 V / 2,16 A

// --- ON/OFF: o setpoint (AN1) é o nível MÁXIMO. Liga em (setpoint - FAIXA) e desliga no setpoint ---
// 30/11/2026: antes era simétrico (SP±10, igual ao 2.SimulacaoOnOff). Agora: setpoint 100 mm -> oscila entre 90 e 100
#define FAIXA               10.0f
// 30/11/2026: com a bomba ligada a leitura fica ~8 mm abaixo do real (efeito da bomba no condicionador)
// e o nível ainda sobe um pouco depois que ela desliga. Medido: o nível real passava ~8 mm do ponto de desligar.
// Por isso a bomba desliga AJUSTE_DESLIGA mm antes do limite de cima.
#define AJUSTE_DESLIGA      8.0f

// ================== PROTÓTIPOS ==================
void ISR_Timer0(void);
void lcd_delay_us(unsigned int us);
unsigned int my_strlen(const char *s);
void lcd_escrever_instrucao(unsigned char c);
void lcd_escrever_dado(unsigned char d);
void lcd_write_pad(unsigned char addr, const char *s);
void init_lcd(void);
void update_display(void);
unsigned int read_adc(unsigned char canal);
void processar_sinal_adc(unsigned char canal_adc, float ganho, float offset,
                         float *ponteiro_saida_calibrada,
                         unsigned int *ponteiro_inteiro_saida,
                         unsigned int *ponteiro_decimal_saida);
void ler_sensores(void);
void acumular_adc(void);
float media_adc(unsigned char canal);
void init_pwm(void);
void set_pwm_duty_tensao(float tensao);
void executar_controlador(void);
void estado_inicializacao(void);
void checar_e_tratar_erros(void);
void estado_desligado(void);
void estado_ligado(void);
void estado_falha(unsigned char err_code);

// ================== VARIÁVEIS GLOBAIS ==================
char buf[32];
char status_line[21];

float altura_atual = 0;
float setpoint = 0;
unsigned int altura_parte_inteira = 0, altura_parte_decimal = 0;
unsigned int sp_inteiro = 0, sp_decimal = 0;

float controle_atual = 0;
float controle_anterior = 0;

float energia_joules = 0;

int erro_code_atual = 0;
unsigned char contador_isr = 0;
volatile unsigned char flag_1_segundo = 0;
volatile unsigned char flag_50ms = 0;
// 30/11/2026: ON/OFF rápido (como a versão antiga): lê e decide a cada 50 ms.
// Filtro: média móvel das últimas 4 rajadas de 8 leituras (32 leituras = 0,2 s),
// para tirar o ruído do motor da bomba sem atrasar a decisão.
#define N_MEDIA_RAPIDA      4
#define DT_CONTROLE         0.05f       // 50 ms
unsigned int buf_an0[N_MEDIA_RAPIDA], buf_an1[N_MEDIA_RAPIDA];
unsigned char idx_media = 0, n_media = 0;

int estado_atual_maquina = 0;
#define ESTADO_INICIALIZACAO 0
#define ESTADO_DESLIGADO     1
#define ESTADO_LIGADO        2
#define ESTADO_FALHA         3

#define LCD_LINE1 0x80
#define LCD_LINE2 0xC0
#define LCD_LINE3 0x94
#define LCD_LINE4 0xD4

// ================== FUNÇÕES AUXILIARES ==================
void lcd_delay_us(unsigned int us) {
    unsigned int i; for(i=0; i<us; i++) { Nop(); }
}

unsigned int my_strlen(const char *s){
    unsigned int i=0; while(s[i] != '\0') i++; return i;
}

// ================== LCD ==================
void lcd_escrever_instrucao(unsigned char c){
    LCD_en=0; LCD_rs=0; LCD_data=c; lcd_delay_us(50);
    LCD_en=1; lcd_delay_us(50); LCD_en=0; lcd_delay_us(50);
}

void lcd_escrever_dado(unsigned char d){
    LCD_en=0; LCD_rs=1; LCD_data=d; lcd_delay_us(20);
    LCD_en=1; lcd_delay_us(20); LCD_en=0; lcd_delay_us(20);
}

// A ISR agora é curta e não mexe no LCD, então não é preciso desligar as interrupções aqui.
// Assim o Timer0 não atrasa e o Ts fica em 1 s certinho.
void lcd_write_pad(unsigned char addr, const char *s){
    unsigned int i, len;
    lcd_escrever_instrucao(addr);
    len = my_strlen(s);
    for(i=0; i<len && i < LCD_COLS; i++){ lcd_escrever_dado(s[i]); }
    for(; i < LCD_COLS; i++){ lcd_escrever_dado(' '); }
}

void init_lcd(){
    lcd_delay_us(20000);                // espera o LCD estabilizar depois de ligar
    lcd_delay_us(20000);
    lcd_escrever_instrucao(0x3C);
    lcd_escrever_instrucao(0x0C);
    lcd_escrever_instrucao(0x01);
    lcd_delay_us(2000);
    lcd_escrever_instrucao(0x06);
}

void update_display(void){
    unsigned int energia_inteira;
    float minimo;
    unsigned int min_int, min_dec;

    sprintf(buf, (const rom char*)"Altura = %u.%u mm", altura_parte_inteira, altura_parte_decimal);
    lcd_write_pad(LCD_LINE1, buf);

    // Linha 2: faixa do ON/OFF (mínimo = setpoint - FAIXA, máximo = setpoint)
    minimo = setpoint - FAIXA;
    if(minimo < 0.0f) minimo = 0.0f;
    min_int = (unsigned int)minimo;
    min_dec = (unsigned int)((minimo - min_int) * 10);
    sprintf(buf, (const rom char*)"Min %u.%u  Max %u.%u", min_int, min_dec, sp_inteiro, sp_decimal);
    lcd_write_pad(LCD_LINE2, buf);

    energia_inteira = (unsigned int)energia_joules;
    sprintf(buf, (const rom char*)"Energia: %u J", energia_inteira);
    lcd_write_pad(LCD_LINE3, buf);

    lcd_write_pad(LCD_LINE4, status_line);
}

// ================== ADC ==================
unsigned int read_adc(unsigned char canal){
    ADCON0 = (canal<<2) | 0x01;
    ADCON0bits.GO=1;
    while(ADCON0bits.GO);
    return ((unsigned int)ADRESH<<8)|ADRESL;
}

void processar_sinal_adc(unsigned char canal_adc, float ganho, float offset,
                         float *ponteiro_saida_calibrada,
                         unsigned int *ponteiro_inteiro_saida,
                         unsigned int *ponteiro_decimal_saida)
{
    float r = media_adc(canal_adc);
    float tensao_instantanea = 5.0f/1023.0f * r;

    *ponteiro_saida_calibrada = (ganho * tensao_instantanea) + offset;

    if(*ponteiro_saida_calibrada < 0.0f)   *ponteiro_saida_calibrada = 0.0f;
    if(*ponteiro_saida_calibrada > 160.0f) *ponteiro_saida_calibrada = 160.0f;

    *ponteiro_inteiro_saida = (unsigned int)(*ponteiro_saida_calibrada);
    *ponteiro_decimal_saida = (unsigned int)((*ponteiro_saida_calibrada - *ponteiro_inteiro_saida) * 10);
}

// Leitura feita no main (antes era dentro da ISR). No C18, conta com float dentro da
// interrupção pode corromper contas com float do programa principal.
void acumular_adc(void){
    unsigned char i;
    unsigned int s0 = 0, s1 = 0;
    for(i = 0; i < 8; i++){
        s0 += read_adc(0);
        s1 += read_adc(1);
    }
    buf_an0[idx_media] = s0;
    buf_an1[idx_media] = s1;
    idx_media++;
    if(idx_media >= N_MEDIA_RAPIDA) idx_media = 0;
    if(n_media < N_MEDIA_RAPIDA) n_media++;
}

float media_adc(unsigned char canal){
    unsigned char i;
    unsigned long soma = 0;
    if(n_media == 0) return (float)read_adc(canal);
    for(i = 0; i < n_media; i++){
        soma += (canal == 0) ? buf_an0[i] : buf_an1[i];
    }
    return (float)soma / (float)(8 * n_media);
}

void ler_sensores(void){
    processar_sinal_adc(0, CAL_A, CAL_B, &altura_atual, &altura_parte_inteira, &altura_parte_decimal);
    processar_sinal_adc(1, SP_A,  SP_B,  &setpoint,     &sp_inteiro,           &sp_decimal);
}

// ================== PWM ==================
// Fosc 8 MHz, prescaler 4, PR2 = 166 -> ~3 kHz. Duty máximo = 4 x (166 + 1) = 668 = 24 V x 27,833
void init_pwm(void) {
    CCP1CON = 0b00001100;
    T2CON = 0b00000101;
    PR2 = 166;                          // antes: 255 (com 255 a bomba recebia só ~65% da tensão)
}

void set_pwm_duty_tensao(float tensao) {
    unsigned int pwm_value;

    if (tensao < 0.0f)  tensao = 0.0f;
    if (tensao > 24.0f) tensao = 24.0f;

    pwm_value = (unsigned int)(tensao * 27.833f);

    CCP1CON = (CCP1CON & 0xCF) | ((pwm_value << 4) & 0x30);
    CCPR1L = pwm_value >> 2;
}

// ================== CONTROLADOR ON/OFF ==================
// Bomba em 24 V (PWM 100%) ou 0 V, com histerese em torno do setpoint (AN1)
void executar_controlador(void) {
    float tensao_aplicada;
    float potencia_inst;
    float limite_inferior = setpoint - FAIXA;
    float limite_superior = setpoint - AJUSTE_DESLIGA;

    if (altura_atual <= limite_inferior) {
        tensao_aplicada = 24.0f;                // liga
    }
    else if (altura_atual >= limite_superior) {
        tensao_aplicada = 0.0f;                 // desliga
    }
    else {
        tensao_aplicada = controle_anterior;    // mantém (faixa de histerese)
    }

    controle_atual = tensao_aplicada;

    // --- ENERGIA (JOULES): soma a cada 50 ms ---
    potencia_inst = (tensao_aplicada * tensao_aplicada) / R_BOMBA;
    energia_joules += potencia_inst * DT_CONTROLE;

    set_pwm_duty_tensao(controle_atual);
    controle_anterior = controle_atual;
}

// ================== MÁQUINA DE ESTADOS ==================
void estado_inicializacao(){
    OSCCON=0x72;                        // oscilador interno 8 MHz

    TRISA=0xFF; TRISB=0xFF;
    TRISC=0b11111000;                   // RC0, RC1 e RC2 como saída
    TRISD=0x00; TRISE=0x00;
    LATC=0; LATD=0; LATE=0;

    ADCON1=0x0C;                        // AN0, AN1 e AN2 analógicas
    ADCON2=0xAD;

    init_lcd();
    init_pwm();
    set_pwm_duty_tensao(0);

    T0CON=0b10000111;                   // Timer0 16 bits, prescaler 1:256
    TMR0H=(unsigned char)(TMR0_LOAD>>8);
    TMR0L=(unsigned char)(TMR0_LOAD & 0xFF);

    RCONbits.IPEN=1;
    INTCON2=0x84;                       // pull-ups do PORTB desligados (resistores externos na placa), TMR0 alta prioridade
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;
    INTCONbits.GIE = 1;

    altura_atual = setpoint = 0.0f;
    energia_joules = 0.0f;
    led_verde = 0; led_vermelho = 0;
    sprintf(status_line, (const rom char*)"INICIANDO...");

    estado_atual_maquina = ESTADO_DESLIGADO;
    erro_code_atual = 0;
}

void checar_e_tratar_erros(void){
    if(boia == 0){
        estado_falha(2);
        return;
    }
    if(altura_atual >= NIVEL_MAX){
        estado_falha(1);
        return;
    }
}

void estado_desligado(){
    checar_e_tratar_erros();
    if(estado_atual_maquina == ESTADO_FALHA) return;

    set_pwm_duty_tensao(0);
    led_vermelho = 0;
    led_verde = 0;
    sprintf(status_line, (const rom char*)"ON/OFF DESABILITADO");

    if(BOTAO_LIGA == 1){
        controle_anterior = 0;
        energia_joules = 0.0f;          // zera ao ligar
        estado_atual_maquina = ESTADO_LIGADO;
    }
}

void estado_ligado(){
    checar_e_tratar_erros();
    if(estado_atual_maquina == ESTADO_FALHA) return;

    led_vermelho = 0;
    led_verde = 1;
    sprintf(status_line, (const rom char*)"ON/OFF HABILITADO");

    if(BOTAO_DESLIGA == 0){
        estado_atual_maquina = ESTADO_DESLIGADO;
    }
}

void estado_falha(unsigned char err_code){
    if(estado_atual_maquina != ESTADO_FALHA && err_code != 0){
        estado_atual_maquina = ESTADO_FALHA;
        erro_code_atual = err_code;
        set_pwm_duty_tensao(0);
        led_vermelho = 1;
        led_verde = 0;
    }
}

// ================== MAIN ==================
void main(){
    estado_atual_maquina = ESTADO_INICIALIZACAO;

    while(1){

        // A cada 50 ms: lê sensores (média móvel de 0,2 s) e decide liga/desliga
        if(flag_50ms == 1){
            flag_50ms = 0;
            acumular_adc();
            ler_sensores();
            if(estado_atual_maquina == ESTADO_LIGADO) {
                executar_controlador();
            }
        }

        // A cada 1 s: só atualiza o LCD
        if(flag_1_segundo == 1) {
            flag_1_segundo = 0;
            update_display();
        }

        switch(estado_atual_maquina){
            case ESTADO_INICIALIZACAO: estado_inicializacao(); break;
            case ESTADO_DESLIGADO:     estado_desligado();     break;
            case ESTADO_LIGADO:        estado_ligado();        break;
            case ESTADO_FALHA:
                if(erro_code_atual == 1)      sprintf(status_line, (const rom char*)"FALHA: NIVEL CRIT");
                else if(erro_code_atual == 2) sprintf(status_line, (const rom char*)"FALHA: BOIA");
                estado_falha(0);

                // Rearme (a placa não tem botão de reset): com a causa resolvida,
                // apertar DESLIGA volta para o estado desligado
                if(boia == 1 && altura_atual < NIVEL_REARME && BOTAO_DESLIGA == 0){
                    led_vermelho = 0;
                    erro_code_atual = 0;
                    estado_atual_maquina = ESTADO_DESLIGADO;
                }
                break;
        }
    }
}

// ================== ISR (só conta o tempo) ==================
#pragma interrupt ISR_Timer0
void ISR_Timer0(void){
    if(INTCONbits.TMR0IF){
        TMR0H = (unsigned char)(TMR0_LOAD >> 8);
        TMR0L = (unsigned char)(TMR0_LOAD & 0xFF);
        INTCONbits.TMR0IF = 0;

        contador_isr++;
        flag_50ms = 1;
        if(contador_isr >= CONTAGEM_MAX_ISR) {
            contador_isr = 0;
            flag_1_segundo = 1;
        }
    }
}

#pragma code high_vector=0x0008
void high_vector(void){
    _asm goto ISR_Timer0 _endasm
}
#pragma code

