clc; clear; close all;

%% === 1. PARÂMETROS ===
Kp  = 12.67;
Tau = 93.465;
Ts  = 1;

% Definindo Setpoints ON/OFF
SP_Centro = 100;
Histerese = 10;   % (90mm/110mm)
SP_Min = SP_Centro - Histerese;  
SP_Max = SP_Centro + Histerese;  

V_max = 24.0;
R_bomba = 11.0; % Resistência equivalente da bomba, medida em 06/11/2026 (23,9 V / 2,16 A)
%% === 2. SIMULAÇÃO ON/OFF ===
Tempo_Sim = 300; 
N = floor(Tempo_Sim/Ts);
t = 0:Ts:(N-1)*Ts;

Polo_Planta_Z  = exp(-Ts / Tau);
Ganho_Planta_Z = Kp * (1 - Polo_Planta_Z);

y_oo = zeros(1, N); 
u_oo = zeros(1, N); 
energia_joules = zeros(1, N); 

u_oo(1) = V_max; 

for k = 2:N
    if y_oo(k-1) <= SP_Min
        u_oo(k) = V_max; 
    elseif y_oo(k-1) >= SP_Max
        u_oo(k) = 0;     
    else
        u_oo(k) = u_oo(k-1); 
    end
    
    % Simulação da Planta
    y_oo(k) = Polo_Planta_Z*y_oo(k-1) + Ganho_Planta_Z*u_oo(k-1);
    
    % Potência
    potencia_inst = (u_oo(k)^2) / R_bomba;
    energia_joules(k) = energia_joules(k-1) + (potencia_inst * Ts);
end

Valor_Final_Energia = energia_joules(end);

%% === 3. PLOTAGEM FINAL ===
figure('Color', 'w'); 

% --- Gráfico 1: Nível ---
subplot(2,1,1);
plot(t, y_oo, 'r', 'LineWidth', 2); hold on;

% Linhas de Referência
yline(SP_Max, 'k--', 'Max', 'LabelHorizontalAlignment', 'left', 'LabelVerticalAlignment', 'bottom');
yline(SP_Min, 'k--', 'Min', 'LabelHorizontalAlignment', 'right', 'LabelVerticalAlignment', 'top');
yline(SP_Centro, 'b-.', 'Ideal', 'LabelHorizontalAlignment', 'center', 'LabelVerticalAlignment', 'middle');

hold off;
title('1. Resposta de Nível (ON/OFF)', 'Color', 'k', 'FontSize', 12);
ylabel('Nível (mm)', 'Color', 'k');
xlabel('Tempo (s)', 'Color', 'k');
grid on;
ylim([0 150]); 
set(gca, 'Color', 'w', 'XColor', 'k', 'YColor', 'k', 'GridColor', 'k', 'GridAlpha', 0.2);

% --- Gráfico 2: Tensão e Energia ---
subplot(2,1,2);

% Eixo Esquerdo 
yyaxis left
plot(t, u_oo, 'r', 'LineWidth', 1.5);
ylabel('Tensão (V)', 'Color', 'r');
ylim([-2 26]);
set(gca, 'YColor', 'r');

% Eixo Direito 
yyaxis right
plot(t, energia_joules, 'k', 'LineWidth', 2);
ylabel('Energia Acumulada (Joules)', 'Color', 'k'); 
set(gca, 'YColor', 'k');

% Título 
title(['2. Consumo Energético. Total: ' num2str(Valor_Final_Energia, '%.0f') ' Joules'], 'Color', 'k');
xlabel('Tempo (s)', 'Color', 'k');
grid on;
set(gca, 'Color', 'w', 'XColor', 'k', 'GridColor', 'k', 'GridAlpha', 0.2);

%% === RESULTADOS CONSOLE ===
fprintf('\n=== RESULTADO ON-OFF ===\n');
fprintf('Energia Total Consumida: %.0f Joules\n', Valor_Final_Energia);