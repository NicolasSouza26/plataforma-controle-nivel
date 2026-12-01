# Manuais

Use na ordem dos números:

1. `1_Guia_Montagem_Placa_TCC.pdf`: visão geral, ferramentas, regras de segurança e as etapas, da placa até os ensaios.
2. `2_Onde_Soldar_Placa_TCC.pdf`: onde soldar cada peça, etapa por etapa, com os jumpers.
3. `3_Montagem_Placa_TCC.pdf`: mapa único com a posição de cada componente.
4. `4_Ligacao_Bancada_TCC.pdf`: cabos entre a placa e a bancada.
5. `5_Roteiro_Ajuste_Calibracao_TCC.pdf`: ajuste do condicionador e calibração do nível.
6. `6_Osciloscopio_Ensaios_TCC.pdf`: onde ligar as pontas do osciloscópio nos ensaios.
7. `7_Placa_TCC_escala_1x1.pdf`: a placa em escala 1:1, para conferência e transferência térmica.

Observação sobre a calibração: os valores esperados no roteiro (`CAL_A ≈ 32,2` e `CAL_B ≈ −1,1`)
valem para o condicionador funcionando como no projeto. Na placa usada no TCC, o trimpot de
offset (RV11) ficou sem efeito, e a calibração foi feita direto em AN0, resultando em
`CAL_A = 89,39` e `CAL_B = −272,1`. O procedimento de medir pontos na régua e ajustar a reta é o mesmo.
