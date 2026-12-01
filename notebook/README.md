# Notebook do Colab

`Ensaios_bancada_nivel.ipynb` lê os arquivos que o osciloscópio Tektronix TBS1102B grava com
**Save All** (`.rar`, `.zip` ou os CSV soltos), converte em nível, calcula os indicadores
(tempo de subida, acomodação, sobressinal, erro em regime; faixa e acionamentos no ON/OFF;
K e τ em malha aberta) e desenha o ensaio sobreposto à simulação.

Para abrir: botão "Abrir no Colab" no README principal, ou, no Colab, Arquivo → Fazer upload
de notebook. As instruções estão na primeira célula.

Para outro controlador, escolha o modo **"Outro (genérico)"** e escreva a lei de controle na
célula 2, ou envie uma simulação pronta em CSV na célula 3.
