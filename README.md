# Plataforma didática para controle de nível

Bancada de controle de nível com placa de controle própria (PIC18F4550), três controladores
prontos (ON/OFF, PI e LQR) e um notebook do Google Colab que gera as curvas de qualquer ensaio
a partir dos arquivos do osciloscópio.

Trabalho de Conclusão de Curso de Engenharia de Controle e Automação, IFSP Câmpus Suzano, 2026.
Autores: Caio Ferreira Batista, Nicolas Isaias Cunha de Souza e Walison Alves Miranda.
Orientador: Prof. João Victor Omar Baldissera.

[![Abrir no Colab](https://colab.research.google.com/assets/colab-badge.svg)](https://colab.research.google.com/github/USUARIO/REPOSITORIO/blob/main/notebook/Ensaios_bancada_nivel.ipynb)

> Depois de criar o repositório, troque `USUARIO/REPOSITORIO` no link acima pelo endereço dele.

![Ensaio do controlador PI comparado à simulação](docs/figuras/ensaio_PI.png)

---

## O que tem aqui

| Pasta | Conteúdo |
|---|---|
| [`firmware/`](firmware) | Código C dos três controladores para o PIC18F4550 (`OnOff.c`, `PI.c`, `LQR.c`) |
| [`notebook/`](notebook) | Notebook do Colab: lê os ensaios do osciloscópio, calcula os indicadores e compara com a simulação |
| [`simulacao/matlab/`](simulacao/matlab) | Scripts MATLAB de projeto e simulação (ON/OFF, PI e LQR) |
| [`dados/`](dados) | Ensaios de 30/11/2026 (CSV do osciloscópio) e ensaios de malha aberta (`.mat`) |
| [`placa/`](placa) | Gerber, modelo 3D (STEP e DXF) e lista de materiais da placa V4 |
| [`manuais/`](manuais) | Guias de montagem, solda, ligação na bancada, ajuste/calibração e uso do osciloscópio |
| [`docs/figuras/`](docs/figuras) | Figuras dos ensaios e da identificação da planta |

O texto completo do TCC será adicionado em `docs/` depois da versão final.

---

## A bancada

- **Tanque superior** com régua em milímetros (seção de cerca de 52 cm², 1 mm ≈ 5,2 ml) e
  **tanque inferior**; a água volta por uma válvula de esfera de ½" (HV 001), mantida na mesma
  abertura nos ensaios.
- **Motobomba** VETOR 37296, 24 V CC (resistência equivalente medida: 11 Ω).
- **Transmissor de pressão** QDW90A (PT 104), 4 a 20 mA, no fundo do tanque.
- **Painel** com fonte de 24 V, botões LIGA (NA) e DESLIGA (NF), lâmpadas AUTOMÁTICO e FALHA,
  boia de nível alto (LSAH 101) e bornes banana de 2 mm.

## A placa de controle (V4)

- PIC18F4550 com oscilador interno de 8 MHz, display LCD 20x4.
- Condicionamento do sinal de 4 a 20 mA com LM358 (subtrator e ganho ajustáveis).
- Acionamento da bomba por PWM (cerca de 3 kHz) com MOSFET IRLZ44N.
- Entradas e saídas do painel isoladas por optoacopladores PC817.
- Montagem, solda, ligação e calibração: veja a pasta [`manuais/`](manuais), na ordem dos números.

## O firmware

Os três firmwares têm a mesma estrutura (base de tempo, leitura dos sensores, máquina de
estados LIGA/DESLIGA, intertravamentos, cálculo de energia e display). **Só muda a função
`executar_controlador()`.** Para testar outro controlador, copie um dos arquivos e reescreva
essa função.

| Item | Valor |
|---|---|
| Compilador | MPLAB C18 (MPLAB X IDE) |
| Gravação | ICSP (PICkit); vetor de interrupção em 0x0008, sem bootloader |
| Período de amostragem | 1 s (PI e LQR); 50 ms nas decisões do ON/OFF |
| Leitura dos sensores | 8 leituras do AD por canal a cada 50 ms; PI e LQR usam a média de 1 s |
| Nível | `h = CAL_A · V + CAL_B`, com `CAL_A = 89,39` e `CAL_B = −272,1` (V em AN0) |
| Referência | `r = 32 · V` (potenciômetro em AN1, 0 a 160 mm) |
| Energia | `E = Σ u²/R_bomba · Ts`, zerada no LIGA |
| PI | `u[k] = u[k−1] + 0,19728·e[k] − 0,19199·e[k−1]` |
| LQR | `u = 0,00695·Σe − 0,25490·h`, com integração condicional (anti-windup) |
| ON/OFF | liga em `r − 10 mm`, desliga quando a leitura chega a `r − 8 mm` |

> A calibração depende de cada placa. Refaça com o multímetro em AN0 e a régua do tanque
> (roteiro em `manuais/5_Roteiro_Ajuste_Calibracao_TCC.pdf`) e troque `CAL_A` e `CAL_B`
> nos três arquivos.

## Modelo da planta

Primeira ordem identificada pela resposta ao degrau de 7,92 V (33% do PWM):

```
G(s) = 12,67 / (93,465 s + 1)        [mm/V]
```

Os controladores foram projetados com esse modelo. Veja em "Limitações conhecidas" a observação
sobre a constante de tempo.

## Como gerar as curvas de um ensaio (notebook)

1. Ligue o osciloscópio Tektronix TBS1102B: **canal 1 na entrada AN0** (nível) e **canal 2 no
   cursor do potenciômetro de referência**; modo de rolagem, **50 s/div**
   (ligação em `manuais/6_Osciloscopio_Ensaios_TCC.pdf`).
2. Ao fim do ensaio, salve com **Save All** no pendrive (pasta `ALLnnnn`).
3. Abra o notebook no Colab (botão no topo), envie a pasta em `.rar` ou `.zip`, preencha os
   valores e rode. Sai o gráfico do ensaio com a simulação e a tabela de indicadores.

O notebook aceita **ON/OFF, PI, LQR, malha aberta** (identifica K e τ) e **qualquer outro
controlador** (modo "Outro"): só a curva do ensaio, a sua lei de controle escrita em Python
ou uma simulação pronta em CSV (por exemplo, exportada do MATLAB).

## Resultados dos ensaios (30/11/2026, degrau de 0 a 55 mm)

| Controlador | Tempo de subida | Acomodação (±2 mm) | Sobressinal | Erro em regime | Energia (firmware) |
|---|---|---|---|---|---|
| ON/OFF | — | — | faixa de 45 a 61 mm | — | 4.772 J (277 s) |
| PI | 27 s | 78 s | 2,8% | +0,2 mm | 896 J (256 s) |
| LQR | 70 s | 191 s | 0,6% | −0,8 mm | 816 J (253 s) |

Cada controlador é avaliado em relação à **sua própria simulação e às suas especificações**,
sem ranking entre eles. Os dados brutos estão em [`dados/ensaios_2026-11-30/`](dados/ensaios_2026-11-30).

## Limitações conhecidas

- **Alimentação de 5 V:** com tudo ligado, a alimentação da placa caiu para cerca de 4,93 V.
  Como o AD usa a alimentação como referência, o firmware lê o nível de 4 a 5 mm acima da régua.
  Recomenda-se ajustar a fonte para 5,00 V nos bornes da placa ou usar referência externa.
- **Trimpot de offset (RV11):** na placa montada, ficou sem efeito (cursor em curto com o GND).
  O ganho foi reduzido no RV12 (≈ 2,9) e o deslocamento é descontado no firmware.
  A resolução ficou em cerca de 0,44 mm por contagem.
- **Leitura com a bomba ligada:** a leitura do nível cai cerca de 8 mm na média (até 25 mm em
  leituras isoladas) enquanto a bomba está em 24 V. A causa não foi confirmada; o ON/OFF
  compensa desligando 8 mm antes.
- **Constante de tempo do modelo:** no registro `dados/malha_aberta/step_33.mat`, o degrau
  começa em t = 30 s; contada a partir do degrau, a constante de tempo é de cerca de 63 s.
  O valor de 93,465 s foi lido sem descontar esses 30 s. O modelo foi mantido porque o ensaio
  de esvaziamento da bancada atual indica cerca de 93 s em torno de 100 mm. Refazer a
  identificação é um bom exercício para as próximas turmas.
- **Energia:** nos ensaios de 30/11, a energia é a estimada pelo firmware; o wattímetro previsto
  na placa não foi usado. Cada controlador foi ensaiado uma vez.

## Licença e como citar

- **Código** (`firmware/`, `notebook/`, `simulacao/`): licença MIT, veja o arquivo [`LICENSE`](LICENSE).
- **Documentos, figuras, dados e arquivos da placa** (`manuais/`, `docs/`, `dados/`, `placa/`):
  licença [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.pt_BR), veja
  [`LICENSE-DOCS.md`](LICENSE-DOCS.md).

Pode usar, modificar e redistribuir, inclusive em aulas e relatórios, desde que cite os autores.

**Como citar:**
BATISTA, Caio Ferreira; SOUZA, Nicolas Isaias Cunha de; MIRANDA, Walison Alves.
*Desenvolvimento de uma plataforma didática para controle de nível e aplicação das estratégias
ON/OFF, PI e LQR.* Trabalho de Conclusão de Curso (Bacharelado em Engenharia de Controle e
Automação) – Instituto Federal de Educação, Ciência e Tecnologia de São Paulo, Câmpus Suzano, 2026.
