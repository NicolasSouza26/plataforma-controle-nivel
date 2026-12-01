clc; clear; close all;

%% === PARÂMETROS ===
Kp  = 12.67;
Tau = 93.465;
Ts  = 1;
A = exp(-Ts / Tau);
B = Kp * (1 - A);

% Parâmetros do Controlador 
Coeff_Erro_Atual = 0.19728;
Coeff_Erro_Ant   = 0.19199;

R_bomba = 11.0; % Resistência equivalente da bomba, medida em 06/11/2026 (23,9 V / 2,16 A)

%% === SIMULAÇÃO PI ===
Tempo_Sim = 300; 
N = floor(Tempo_Sim/Ts);
t = 0:Ts:(N-1)*Ts;

y = zeros(1, N);    
u = zeros(1, N);    
erro = zeros(1, N); 
energia_joules = zeros(1, N); 

u_anterior = 0;     
Setpoint = 100;

fprintf('Simulando PI...\n');

for k = 1:N-1
    erro(k) = Setpoint - y(k);
    
    if k == 1
        erro_ant_val = 0;
    else
        erro_ant_val = erro(k-1);
    end
    
    % Equação do PI
    u_calculado = u_anterior + (Coeff_Erro_Atual * erro(k)) - (Coeff_Erro_Ant * erro_ant_val);
    
    % Saturação
    if u_calculado > 24
        u_calculado = 24;
    elseif u_calculado < 0
        u_calculado = 0;
    end
    
    u(k) = u_calculado;
    u_anterior = u(k); 
    
    y(k+1) = A*y(k) + B*u(k);
    
    potencia_inst = (u(k)^2) / R_bomba;
    if k == 1
        energia_joules(k) = potencia_inst * Ts;
    else
        energia_joules(k) = energia_joules(k-1) + (potencia_inst * Ts);
    end
end

u(N) = u(N-1); 
energia_joules(N) = energia_joules(N-1) + ((u(N)^2)/R_bomba * Ts);

Energia_Total_Joules = energia_joules(end);

%% === PLOT ===
figure('Color', 'w');

% --- Gráfico 1: Nível ---
subplot(2,1,1);
plot(t, y, 'Color', [0 0.6 0], 'LineWidth', 2); hold on;
yline(Setpoint, 'k--', 'Setpoint', ...
    'LabelHorizontalAlignment', 'right', ...
    'LabelVerticalAlignment', 'bottom');
hold off;
title('1. Resposta de Nível (Controlador PI)', 'Color', 'k', 'FontSize', 12);
ylabel('Nível (mm)', 'Color', 'k');
grid on;
ylim([0 120]); 
set(gca, 'Color', 'w', 'XColor', 'k', 'YColor', 'k', 'GridColor', 'k', 'GridAlpha', 0.2);

% --- Gráfico 2: Tensão e Energia ---
subplot(2,1,2);
yyaxis left
p1 = plot(t, u, 'Color', [0 0.6 0], 'LineWidth', 1.5);
ylabel('Tensão (V)', 'Color', 'k');
set(gca, 'YColor', [0 0.6 0]); 
ylim([-2 26]);
yyaxis right
p2 = plot(t, energia_joules, 'k', 'LineWidth', 2);
ylabel('Energia Acumulada (Joules)', 'Color', 'k');
set(gca, 'YColor', 'k');
title(['2. Consumo Energético. Total: ' num2str(Energia_Total_Joules, '%.0f') ' Joules'], 'Color', 'k');
xlabel('Tempo (s)', 'Color', 'k');
grid on;
lgd = legend([p1, p2], {'Tensão (V)', 'Energia (Joules)'}, ...
    'Location', 'best', ...
    'TextColor', 'k', ...
    'Color', 'w'); 
set(gca, 'Color', 'w', 'XColor', 'k', 'GridColor', 'k', 'GridAlpha', 0.2);

%% === RESULTADOS ===
fprintf('\n=== RESULTADO PI ===\n');
fprintf('Energia Total Consumida: %.1f Joules\n', Energia_Total_Joules);

exportgraphics(gcf, 'Resultado_PI_Joules.png', 'Resolution', 300);