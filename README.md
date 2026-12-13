<h1 align="center">Plataforma didática para controle de nível</h1>

<p align="center">
  Bancada de nível com placa de controle própria, três controladores prontos (ON/OFF, PI e LQR)<br>
  e um notebook do Colab que transforma qualquer ensaio do osciloscópio em gráfico e indicadores.
</p>

<p align="center">
  <a href="https://colab.research.google.com/github/NicolasSouza26/plataforma-controle-nivel/blob/main/notebook/Ensaios_bancada_nivel.ipynb"><img src="https://colab.research.google.com/assets/colab-badge.svg" alt="Abrir no Colab"></a>
  <img src="https://img.shields.io/badge/microcontrolador-PIC18F4550-blue" alt="PIC18F4550">
  <img src="https://img.shields.io/badge/c%C3%B3digo-MIT-green" alt="Licença MIT">
  <img src="https://img.shields.io/badge/documentos-CC%20BY%204.0-lightgrey" alt="Licença CC BY 4.0">
  <img src="https://img.shields.io/badge/IFSP-C%C3%A2mpus%20Suzano-darkgreen" alt="IFSP Suzano">
</p>

<p align="center">
  ▶️ <a href="https://youtu.be/r1Mh5ILoWHw"><b>Vídeo dos ensaios ON/OFF, PI e LQR na bancada (~6 min)</b></a>
</p>

<p align="center">
  <img src="docs/fotos/bancada_completa.jpg" width="85%" alt="Bancada de nível com a placa de controle e o osciloscópio">
</p>

---

## Sobre o projeto

Este repositório reúne tudo o que foi desenvolvido no Trabalho de Conclusão de Curso de
Engenharia de Controle e Automação do IFSP Câmpus Suzano (2026): a placa de controle, os
firmwares, os scripts de simulação, os dados dos ensaios e os manuais de montagem.

A ideia é que a bancada funcione como um **kit didático**: a eletrônica, a leitura do nível, o
acionamento da bomba e o cálculo de energia já estão prontos, e quem quiser estudar um novo
controlador só precisa escrever a lei de controle. Os professores de controle do câmpus já usam
a planta para testar outros controladores além dos três deste trabalho.

**Destaques**
- Placa de face simples com PIC18F4550, condicionamento do sinal de 4 a 20 mA, PWM para a bomba de 24 V e interface isolada com o painel.
- Três firmwares com a mesma base: **só a função `executar_controlador()` muda**.
- Estimativa de energia de cada ensaio feita pelo próprio firmware.
- Notebook do Colab: envie o `.rar` do osciloscópio e receba o gráfico do ensaio sobreposto à simulação, para qualquer controlador.
- Manuais passo a passo para montar outra placa, da solda à calibração.
- [Guia do circuito](docs/Guia_circuito_placa.pdf): cada bloco da placa explicado do zero, com o esquemático do Proteus ao lado de um circuito simplificado.

---

## Como funciona

```mermaid
flowchart LR
    TQ[("Tanque superior")] --> T["Transmissor de pressão<br/>4 a 20 mA"]
    T --> C["Condicionador<br/>LM358"]
    C -- "AN0 (nível)" --> P["PIC18F4550<br/>ON/OFF · PI · LQR"]
    SP["Potenciômetro<br/>de referência"] -- "AN1" --> P
    BT["Botões LIGA/DESLIGA<br/>e boia"] -- "PC817" --> P
    P -- "PWM ~3 kHz" --> Q["MOSFET<br/>IRLZ44N"] --> B["Motobomba 24 V"] --> TQ
    P --> L["Display LCD 20x4"]
    P -- "PC817" --> LP["Lâmpadas do painel"]
    C -. "canal 1" .-> O["Osciloscópio<br/>TBS1102B"]
    O -. "CSV" .-> N["Notebook<br/>Google Colab"]
```

<table>
  <tr>
    <td align="center" width="33%"><img src="docs/fotos/tanque_transmissor.jpg" alt="Tanque com régua e transmissor de pressão"><br><sub><b>Tanque</b> com régua e transmissor de pressão no fundo</sub></td>
    <td align="center" width="33%"><img src="docs/fotos/placa_com_lcd.jpg" alt="Placa de controle montada com o display"><br><sub><b>Placa de controle V4</b> ligada à bancada</sub></td>
    <td align="center" width="33%"><img src="docs/fotos/painel_bancada.jpg" alt="Painel da bancada"><br><sub><b>Painel</b> com LIGA, DESLIGA e lâmpadas</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/fotos/placa_montada.jpg" alt="Placa montada, lado dos componentes"><br><sub>Lado dos componentes</sub></td>
    <td align="center"><img src="docs/fotos/placa_lado_cobre.jpg" alt="Placa, lado do cobre"><br><sub>Lado do cobre (face simples)</sub></td>
    <td align="center"><img src="docs/fotos/display_onoff.jpg" alt="Display mostrando nível, referência e energia"><br><sub>Display: nível, referência e energia</sub></td>
  </tr>
</table>

---

## Resultados

Ensaios de 30/11/2026, com degrau de referência de 0 a 55 mm. Cada controlador é comparado com a
**sua própria simulação**: o objetivo é testar a plataforma, não escolher um vencedor.

<table>
  <tr>
    <td align="center" width="50%"><img src="docs/figuras/ensaio_PI.png" alt="Ensaio do PI"><br><sub><b>PI</b>: ensaio × simulação</sub></td>
    <td align="center" width="50%"><img src="docs/figuras/ensaio_LQR.png" alt="Ensaio do LQR"><br><sub><b>LQR</b>: ensaio × simulação</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/figuras/ensaio_ONOFF.png" alt="Ensaio do ON/OFF"><br><sub><b>ON/OFF</b>: ensaio × simulação (faixas azuis: bomba ligada)</sub></td>
    <td align="center"><img src="docs/fotos/osciloscopio_ensaio_pi.jpg" alt="Tela do osciloscópio no ensaio do PI"><br><sub>Tela do osciloscópio durante o ensaio do PI</sub></td>
  </tr>
</table>

| Controlador | Tempo de subida | Acomodação (±2 mm) | Sobressinal | Erro em regime | Energia estimada |
|---|---|---|---|---|---|
| ON/OFF | — | — | faixa de 45 a 61 mm | — | 4.772 J em 277 s |
| PI | 27 s | 78 s | 2,8% | +0,2 mm | 896 J em 256 s |
| LQR | 70 s | 191 s | 0,6% | −0,8 mm | 816 J em 253 s |

---

## Comece por aqui

<table>
  <tr>
    <th width="33%">📈 Quero analisar um ensaio</th>
    <th width="33%">🧪 Quero testar outro controlador</th>
    <th width="33%">🔧 Quero montar uma placa</th>
  </tr>
  <tr valign="top">
    <td>
      1. Ligue o osciloscópio: <b>canal 1 em AN0</b> e <b>canal 2 no potenciômetro</b>, modo de rolagem, 50 s/div.<br>
      2. No fim do ensaio, <b>Save All</b> no pendrive.<br>
      3. Abra o <a href="https://colab.research.google.com/github/NicolasSouza26/plataforma-controle-nivel/blob/main/notebook/Ensaios_bancada_nivel.ipynb">notebook no Colab</a>, envie a pasta em <code>.rar</code> ou <code>.zip</code> e rode.
    </td>
    <td>
      1. Copie um dos arquivos de <a href="firmware"><code>firmware/</code></a>.<br>
      2. Reescreva só a função <code>executar_controlador()</code>.<br>
      3. Grave, faça o ensaio e, no notebook, escolha o modo <b>"Outro"</b>: ele aceita a sua lei em Python ou uma simulação do MATLAB em CSV.
    </td>
    <td>
      1. Gerber, modelo 3D e lista de materiais em <a href="placa"><code>placa/</code></a>.<br>
      2. Siga os PDFs de <a href="manuais"><code>manuais/</code></a> na ordem dos números.<br>
      3. Calibre com o multímetro em AN0 e a régua do tanque.<br>
      4. Para entender o porquê de cada componente, leia o <a href="docs/Guia_circuito_placa.pdf">guia do circuito</a>.
    </td>
  </tr>
</table>

---

## Detalhes técnicos

<details>
<summary><b>A bancada</b></summary>

- Tanque superior com régua em milímetros (seção de cerca de 52 cm², 1 mm ≈ 5,2 ml) e tanque inferior; a água volta por uma válvula de esfera de ½" (HV 001), mantida na mesma abertura nos ensaios.
- Motobomba VETOR 37296, 24 V CC (resistência equivalente medida: 11 Ω).
- Transmissor de pressão QDW90A (PT 104), 4 a 20 mA, no fundo do tanque.
- Painel com fonte de 24 V, botões LIGA (NA) e DESLIGA (NF), lâmpadas AUTOMÁTICO e FALHA, boia de nível alto (LSAH 101) e bornes banana de 2 mm.
</details>

<details>
<summary><b>O firmware</b></summary>

| Item | Valor |
|---|---|
| Compilador | MPLAB C18 (MPLAB X IDE) |
| Gravação | ICSP (PICkit); vetor de interrupção em 0x0008, sem bootloader |
| Oscilador | interno, 8 MHz |
| Período de amostragem | 1 s (PI e LQR); 50 ms nas decisões do ON/OFF |
| Leitura dos sensores | 8 leituras do AD por canal a cada 50 ms; PI e LQR usam a média de 1 s |
| Nível | `h = CAL_A · V + CAL_B`, com `CAL_A = 89,39` e `CAL_B = −272,1` (V em AN0) |
| Referência | `r = 32 · V` (potenciômetro em AN1, 0 a 160 mm) |
| Energia | `E = Σ u²/R_bomba · Ts`, zerada no LIGA |
| PI | `u[k] = u[k−1] + 0,19728·e[k] − 0,19199·e[k−1]` |
| LQR | `u = 0,00695·Σe − 0,25490·h`, com integração condicional (anti-windup) |
| ON/OFF | liga em `r − 10 mm`; desliga quando a leitura chega a `r − 8 mm` |

A calibração depende de cada placa: refaça com o multímetro em AN0 e a régua do tanque
(`manuais/5_Roteiro_Ajuste_Calibracao_TCC.pdf`) e troque `CAL_A` e `CAL_B` nos três arquivos.
</details>

<details>
<summary><b>Modelo da planta</b></summary>

Primeira ordem, identificada pela resposta ao degrau de 7,92 V (33% do PWM):

```
G(s) = 12,67 / (93,465 s + 1)        [mm/V]
```

<p align="center"><img src="docs/figuras/degrau_malha_aberta.png" width="80%" alt="Resposta ao degrau em malha aberta"></p>

Os controladores foram projetados com esse modelo. Veja em "Limitações conhecidas" a observação
sobre a constante de tempo.
</details>

<details>
<summary><b>Limitações conhecidas</b></summary>

- **Alimentação de 5 V:** com tudo ligado, a alimentação da placa caiu para cerca de 4,93 V. Como o AD usa a alimentação como referência, o firmware lê o nível de 4 a 5 mm acima da régua. Recomenda-se ajustar a fonte para 5,00 V nos bornes da placa ou usar referência externa.
- **Trimpot de offset (RV11):** na placa montada, ficou sem efeito (cursor em curto com o GND). O ganho foi reduzido no RV12 (≈ 2,9) e o deslocamento é descontado no firmware; a resolução ficou em cerca de 0,44 mm por contagem.
- **Leitura com a bomba ligada:** a leitura do nível cai cerca de 8 mm na média (até 25 mm em leituras isoladas) enquanto a bomba está em 24 V. A causa não foi confirmada; o ON/OFF compensa desligando 8 mm antes.
- **Constante de tempo do modelo:** no registro `dados/malha_aberta/step_33.mat`, o degrau começa em t = 30 s; contada a partir do degrau, a constante de tempo é de cerca de 63 s. O valor de 93,465 s foi lido sem descontar esses 30 s. O modelo foi mantido porque o ensaio de esvaziamento da bancada atual indica cerca de 93 s em torno de 100 mm. Refazer a identificação é um bom exercício para as próximas turmas.
- **Energia:** nos ensaios de 30/11, a energia é a estimada pelo firmware; o wattímetro previsto na placa não foi usado. Cada controlador foi ensaiado uma vez.
</details>

---

## Estrutura do repositório

```
plataforma-controle-nivel/
├── firmware/            código C dos três controladores (PIC18F4550)
├── notebook/            notebook do Colab para os ensaios
├── simulacao/matlab/    projeto e simulação (ON/OFF, PI, LQR)
├── dados/
│   ├── ensaios_2026-11-30/   CSV, tela e configuração do osciloscópio
│   └── malha_aberta/         respostas ao degrau (.mat)
├── placa/               Gerber, STEP, DXF e lista de materiais
├── manuais/             montagem, solda, ligação, calibração e osciloscópio
└── docs/                figuras, fotos e guia do circuito
```

O texto completo do TCC será adicionado em `docs/` depois da versão final.

---

## Equipe

| | |
|---|---|
| **Autores** | Caio Ferreira Batista · Nicolas Isaias Cunha de Souza · Walison Alves Miranda |
| **Orientador** | Prof. João Victor Omar Baldissera |
| **Instituição** | Instituto Federal de São Paulo, Câmpus Suzano · Engenharia de Controle e Automação · 2026 |

## Licença e como citar

- **Código** (`firmware/`, `notebook/`, `simulacao/`): licença MIT, veja o arquivo [`LICENSE`](LICENSE).
- **Documentos, figuras, fotos, dados e arquivos da placa** (`manuais/`, `docs/`, `dados/`, `placa/`): licença [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.pt_BR), veja [`LICENSE-DOCS.md`](LICENSE-DOCS.md).

Pode usar, modificar e redistribuir, inclusive em aulas e relatórios, desde que cite os autores:

> BATISTA, Caio Ferreira; SOUZA, Nicolas Isaias Cunha de; MIRANDA, Walison Alves.
> *Desenvolvimento de uma plataforma didática para controle de nível e aplicação das estratégias
> ON/OFF, PI e LQR.* Trabalho de Conclusão de Curso (Bacharelado em Engenharia de Controle e
> Automação) – Instituto Federal de Educação, Ciência e Tecnologia de São Paulo, Câmpus Suzano, 2026.
