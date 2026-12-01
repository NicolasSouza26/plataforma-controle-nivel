clc; clear; close all;

%% === PARÂMETROS ===
Kp  = 12.67;
Tau = 93.465;
Ts  = 1;
R_bomba = 11.0; % Resistência equivalente da bomba, medida em 06/11/2026 (23,9 V / 2,16 A)

% Modelo Discreto
A = exp(-Ts / Tau);
B = Kp * (1 - A);
C = 1;

% Matrizes Aumentadas (Com Integrador)
A_aug = [A 0; -C 1]; 
B_aug = [B; 0];

%% === SINTONIA LQR ===
Q = [0.1 0; 0 2]; 
R = 40000;   % antes: 4000. Com 40000 o LQR acomoda no mesmo tempo do PI (F = 7), cerca de 187 s

% Cálculo dos Ganhos
[K_lqr, ~, ~] = dlqr(A_aug, B_aug, Q, R);
K_x = K_lqr(1); % Ganho Proporcional
K_i = K_lqr(2); % Ganho Integral

% Exibe valores para o PIC
fprintf('\n=== VALORES PIC ===\n');
fprintf('float K_LQR_P = %.5f;\n', K_x);
fprintf('float K_LQR_I = %.5f;\n', -K_i);
fprintf('===================\n');

%% === SIMULAÇÃO ===
t = 0:Ts:300;
N = length(t);
u = zeros(1,N); 
y = zeros(1,N); 
energia_joules = zeros(1,N); 

xi = 0; 
ref = 100; 

fprintf('Simulando LQR\n');

for k = 1:N-1
    erro = ref - y(k);
    
    % ação de controle
    u_calc = (xi * (-K_i)) - (y(k) * K_x);
    
    if (u_calc >= 0 && u_calc <= 24)
        xi = xi + erro; 
    else
        xi = xi; 
    end
    
    % u final
    u_final = (xi * (-K_i)) - (y(k) * K_x);
    
    if u_final > 24
        u_final = 24; 
    elseif u_final < 0
        u_final = 0; 
    end
    
    u(k) = u_final;
    
    %Planta
    y(k+1) = A*y(k) + B*u(k);
    

    potencia_inst = (u(k)^2) / R_bomba;
    if k == 1
        energia_joules(k) = potencia_inst * Ts;
    else
        energia_joules(k) = energia_joules(k-1) + (potencia_inst * Ts);
    end
end

% Ajuste para último ponto
u(N) = u(N-1);
energia_joules(N) = energia_joules(N-1) + ((u(N)^2)/R_bomba * Ts);

Energia_Total_Joules = energia_joules(end);

%% === PLOTAGEM===
figure('Color','w');

% --- Gráfico 1: Nível ---
subplot(2,1,1);
plot(t, y, 'Color', [0 0.447 0.741], 'LineWidth', 2); hold on; 
yline(ref, 'k--', 'Setpoint', ...
    'LabelHorizontalAlignment', 'right', ...
    'LabelVerticalAlignment', 'bottom');
hold off;
title('1. Resposta de Nível (Controlador LQR)', 'Color', 'k', 'FontSize', 12);
ylabel('Nível (mm)', 'Color', 'k');
grid on;
ylim([0 120]);
set(gca, 'Color', 'w', 'XColor', 'k', 'YColor', 'k', 'GridColor', 'k', 'GridAlpha', 0.2);

% --- Gráfico 2: Tensão e Energia ---
subplot(2,1,2);
yyaxis left
p1 = plot(t, u, 'Color', [0 0.447 0.741], 'LineWidth', 1.5);
ylabel('Tensão (V)', 'Color', 'k');
set(gca, 'YColor', [0 0.447 0.741]);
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
fprintf('\n=== RESULTADO LQR (MATLAB) ===\n');
fprintf('Energia Total: %.1f Joules\n', Energia_Total_Joules);
fprintf('Tempo de Simulação: %.0f segundos\n', t(end));
fprintf('==============================\n');

exportgraphics(gcf, 'Resultado_LQR_Joules.png', 'Resolution', 300);
fprintf('Gráfico salvo como "Resultado_LQR_Joules.png".\n');