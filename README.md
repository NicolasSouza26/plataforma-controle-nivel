# Plataforma didática de controle de nível

Bancada de controle de nível com placa própria baseada no **PIC18F4550**. Ela mede o nível por um transmissor de 4 a 20 mA, aciona a bomba por PWM e permite trocar o algoritmo de controle sem mexer na eletrônica. Foi testada com três estratégias: **ON/OFF com histerese, PI e LQR com ação integral**.

Trabalho de Conclusão de Curso de Engenharia de Controle e Automação, IFSP Câmpus Suzano (2026).

**Autores:** Caio Ferreira Batista, Nicolas Isaias Cunha de Souza e Walisson Alves Miranda
**Orientador:** Prof. João Victor Omar Baldissera

![Bancada com a placa de controle ligada ao painel](docs/img/bancada.jpg)

▶️ **Vídeo dos ensaios (ON/OFF, PI e LQR, ~6 min):** [assistir no YouTube](https://youtu.be/r1Mh5ILoWHw)

---

## O que tem neste repositório

```
firmware/        código dos três controladores (PIC18F4550)
hardware/        esquemático e leiaute (Proteus), lista de materiais
docs/            monografia, guia do circuito, imagens
analise/         notebook do Colab que gera as curvas dos ensaios
```

## Como a plataforma funciona

1. O **transmissor** no fundo do tanque converte a pressão em corrente de 4 a 20 mA. O shunt de 250 Ω do painel transforma essa corrente em tensão, de 1 a 5 V.
2. A **placa** tira o deslocamento do sinal e o amplifica (LM358), protege a entrada com um zener de 5,1 V e entrega a tensão ao conversor AD do PIC.
3. O **PIC** calcula o nível, roda o controlador em intervalos fixos (base de tempo de 50 ms) e aciona a bomba de 24 V por PWM, por meio de um MOSFET IRLZ44N.
4. Os botões LIGA e DESLIGA, a bóia e as lâmpadas do painel passam por **optoacopladores PC817**, de modo que o pino do PIC nunca fica exposto aos 24 V.
5. Um **display LCD 20×4** mostra o nível, o setpoint, o controlador ativo e a energia estimada.

O firmware separa o que é comum a qualquer controlador (leitura dos sensores, base de tempo, máquina de estados, intertravamentos e cálculo de energia) da lei de controle. Para testar um controlador novo, só a lei de controle muda.

## Hardware

### Pinos do PIC18F4550

| Pino | Função |
|---|---|
| AN0 (2) | Nível, depois do condicionador |
| AN1 (3) | Setpoint (potenciômetro) |
| RB0, RB1, RB2 (33 a 35) | LIGA, DESLIGA e bóia (via PC817) |
| RC2/CCP1 (17) | PWM da bomba (gate do MOSFET) |
| RC0, RC1 (15, 16) | Lâmpadas do painel (via PC817) |
| PORTD, RE0, RE1 | Display LCD (8 bits, E e RS) |
| MCLR, RB6, RB7 | Gravação pelo conector ICSP |

Oscilador interno de 8 MHz, sem cristal.

### Ligação ao painel

| Ligar | Não ligar |
|---|---|
| PT 104 + no pino 1 do J3 | PT 104 − (já está no GND do painel) |
| GND comum pelo borne de alimentação | Pino 2 do J3 (+24 V do transmissor) |
| +24 V e +5 V no borne de alimentação | Borne PAINEL_24V |

> ⚠️ Ligar o pino 2 do J3 ao PT 104 + coloca 24 V direto no shunt do painel (~96 mA, ~2,3 W) e pode queimá-lo.

A alimentação de 24 V vem do painel, e a de 5 V de uma fonte separada; as duas se encontram em um único ponto de GND na placa.

### Lista de materiais

Custo de material de **cerca de R$ 222 por placa** (dezembro de 2026), sem contar a fabricação da placa de circuito impresso. A lista completa está em [`hardware/lista_de_materiais.csv`](hardware/lista_de_materiais.csv).

## Firmware

Há um firmware para cada estratégia em `firmware/`:

| Pasta | Controlador |
|---|---|
| `onoff/` | ON/OFF com histerese |
| `pi/` | PI incremental, projetado pelo lugar das raízes no plano z |
| `lqr/` | LQR com ação integral e anti-windup |

Os três usam o mesmo mapeamento de pinos e a mesma base de tempo. Para compilar, abra no MPLAB X (os fontes usam o cabeçalho `p18f4550.h`). Para gravar, use um PICkit pelo conector ICSP da placa, sem tirar o PIC do soquete.

### Calibração

A reta de calibração usada nos três firmwares é:

```
h (mm) = 89,39 · V_AN0 − 272,1
```

Ela foi obtida com seis pontos, de 10 a 110 mm, medindo a tensão no AN0 com multímetro e o nível na régua do tanque. **Vale para esta placa.** Se outra placa for montada ou os trimpots forem ajustados, refaça a calibração.

## Limitações conhecidas

- Na placa montada, o cursor do trimpot de offset (RV11) ficou em curto com o GND. O offset passou a ser descontado na calibração, e a resolução ficou em ~0,44 mm por contagem do AD, em vez dos 0,16 mm de projeto.
- Com a bomba ligada, a leitura cai alguns milímetros. A causa provável é a corrente da bomba passando pelo mesmo cabo de GND do sinal. Para corrigir: um fio de referência dedicado ao PT 104 −, ou ler o AD com o PWM zerado.
- No pior caso (saída do LM358 saturada), o resistor de 1 kΩ antes do zener dissipa ~0,29 W. Para uma próxima versão, use um resistor de 1/2 W.

## Como citar

Se usar este material em aulas ou trabalhos, cite:

> BATISTA, Caio Ferreira; SOUZA, Nicolas Isaias Cunha de; MIRANDA, Walisson Alves. **Desenvolvimento de uma plataforma didática para controle de nível e aplicação das estratégias ON/OFF, PI e LQR**. 2026. Trabalho de Conclusão de Curso (Bacharelado em Engenharia de Controle e Automação) – Instituto Federal de São Paulo, Câmpus Suzano, Suzano, 2026.

## Licença

- Código (`firmware/`, `analise/`): [MIT](LICENSE)
- Documentos, figuras e esquemáticos (`docs/`, `hardware/`): [CC BY 4.0](docs/LICENCA_DOCUMENTOS.md)

Você pode usar, modificar e redistribuir, desde que cite os autores.
