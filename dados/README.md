# Dados

## `ensaios_2026-11-30/`

Ensaios com degrau de referência de 0 a 55 mm, tanque superior vazio no início e válvula de
saída na mesma abertura. Registro com o osciloscópio Tektronix TBS1102B em modo de rolagem,
50 s/div (2.500 pontos, um a cada 0,2 s), salvo com **Save All**.

| Pasta | Controlador | LIGA no registro | Duração após o LIGA | Energia (display) |
|---|---|---|---|---|
| `ONOFF_ALL0005` | ON/OFF | ≈ 1,8 s | ≈ 277 s | 4.772 J |
| `PI_ALL0003` | PI | ≈ 9,2 s | ≈ 256 s | 896 J |
| `LQR_ALL0004` | LQR | ≈ 18,0 s | ≈ 253 s | 816 J |

Arquivos de cada pasta:
- `FnnnnCH1.CSV`: canal 1, tensão na entrada AN0 do PIC (nível).
- `FnnnnCH2.CSV`: canal 2, tensão no cursor do potenciômetro de referência.
- `FnnnnTEK.BMP`: cópia da tela do osciloscópio.
- `FnnnnTEK.SET`: configuração do osciloscópio (pode ser carregada nele para repetir o ensaio).

Nos CSV, as colunas 4 e 5 são o tempo (s) e a tensão (V). Conversão usada no TCC, na mesma
escala do firmware (alimentação medida de 4,93 V):

```
nível (mm)      = 89,39 · V_CH1 · (5 / 4,93) − 272,1
referência (mm) = 32 · V_CH2 · (5 / 4,93)
```

No fim de cada registro, a leitura cai de uma vez para cerca de −65 mm: é o fim do ensaio (desligamento da bancada), não o nível real. O notebook corta o registro nesse ponto.

`Ensaios_3_controladores_mm.csv`: os três ensaios já convertidos em milímetros (separador `;`,
vírgula decimal), com o nível bruto, o nível filtrado e a referência.

## `malha_aberta/`

Registros de resposta ao degrau em malha aberta (arquivos do MATLAB/Simulink, estrutura com
`time` e `signals.values`). Colunas de `signals.values`: 1 = ciclo de trabalho do PWM (%),
2 = nível medido (mm), 3 = nível filtrado (mm). O número do arquivo é o ciclo de trabalho:
`step_33.mat` é o degrau de 33% (7,92 V) usado na identificação do TCC.

Atenção: nesses registros o degrau é aplicado em **t = 30 s**. Conte a constante de tempo a
partir desse instante.
