clc; clear; close all;

Kp  = 12.67;
Tau = 93.465;
Ts  = 1;

A = exp(-Ts / Tau);
B = Kp * (1 - A);
C = 1;

A_aug = [A 0; -C 1]; 
B_aug = [B; 0];

Q = [0.1 0; 0 2]; 
R = 40000;   % antes: 4000. Com 40000 o LQR acomoda no mesmo tempo do PI (F = 7), cerca de 187 s

[K_lqr, S, e] = dlqr(A_aug, B_aug, Q, R);
K_x = K_lqr(1); 
K_i = K_lqr(2); 

fprintf('\n===VALORES PIC===\n');
fprintf('float K_LQR_P = %.5f;\n', K_x);
fprintf('float K_LQR_I = %.5f;\n', -K_i);
fprintf('===============================================\n');

t = 0:Ts:300;
N = length(t);
u = zeros(1,N); 
y = zeros(1,N); 
xi = 0; 
ref = 100; 

for k = 1:N-1
    erro = ref - y(k);
    
    u_calc = (xi * (-K_i)) - (y(k) * K_x);
    
    if (u_calc >= 0 && u_calc <= 24)
        xi = xi + erro; 
    else
        xi = xi; 
    end
    
    u_final = (xi * (-K_i)) - (y(k) * K_x);
    
    if u_final > 24, u_final = 24; elseif u_final < 0, u_final = 0; end
    u(k) = u_final;
    
    y(k+1) = A*y(k) + B*u(k);
end

figure('Color','w');
subplot(2,1,1); 
plot(t, y, 'LineWidth', 2); grid on; 
title('Resposta de Nível - Sintonia Balanceada'); ylabel('Nível (mm)');
yline(100, 'r--'); ylim([0 120]);
subplot(2,1,2); 
plot(t(1:end-1), u(1:end-1), 'r', 'LineWidth', 2); grid on; 
title('Esforço de Controle (Tensão)'); ylabel('Volts'); 
ylim([0 25]); yline(24, 'k--');

Energia_Teorica = sum(u);
fprintf('\n------------------------------------------------\n');
fprintf('RESULTADO TEÓRICO (MATLAB):\n');
fprintf('Energia Gasta (Índice de Esforço): %.1f V.s\n', Energia_Teorica);
fprintf('Tempo de Simulação: %.0f segundos\n', t(end));
fprintf('------------------------------------------------\n');

R_bomba_real = 11.0; % medida em 06/11/2026 (23,9 V / 2,16 A)
Potencia_Inst = (u.^2) / R_bomba_real;
Energia_Joules = sum(Potencia_Inst) * Ts;

fprintf('\n=== RESULTADO EM JOULES ===\n');
fprintf('Resistência usada: %.1f Ohms\n', R_bomba_real);
fprintf('Energia Total: %.1f Joules\n', Energia_Joules);
fprintf('===========================\n');