% ============================================================
% Gas Detection System - MATLAB
% Requires: "MATLAB Support Package for Arduino Hardware"
%           (Home tab -> Add-Ons -> Get Hardware Support Packages)
% Target  : Arduino Uno/Nano/Mega connected via USB
%
% Wiring:
%   MQ-2 AOUT -> A0
%   Buzzer    -> D8
%   Red LED   -> D7
%   Green LED -> D6
% ============================================================

a = arduino();   % auto-detects the connected board; or e.g. arduino('COM3','Uno')

buzzerPin = 'D8';
redPin    = 'D7';
greenPin  = 'D6';
gasPin    = 'A0';

configurePin(a, buzzerPin, 'DigitalOutput');
configurePin(a, redPin, 'DigitalOutput');
configurePin(a, greenPin, 'DigitalOutput');

GAS_THRESHOLD_V = 1.5;    % volts; readVoltage() returns 0-5V on the Uno.
                          % Calibrate for your own sensor/environment.
WARMUP_SECONDS  = 20;

fprintf('Warming up sensor...\n');
tWarmup = tic;
while toc(tWarmup) < WARMUP_SECONDS
    writeDigitalPin(a, greenPin, 1);
    pause(0.2);
    writeDigitalPin(a, greenPin, 0);
    pause(0.2);
end
fprintf('Sensor ready.\n');

while true
    gasVoltage = readVoltage(a, gasPin);
    fprintf('Gas Level: %.3f V\n', gasVoltage);

    if gasVoltage > GAS_THRESHOLD_V
        writeDigitalPin(a, redPin, 1);
        writeDigitalPin(a, greenPin, 0);
        writeDigitalPin(a, buzzerPin, 1);
        fprintf('*** GAS LEAK DETECTED ***\n');
    else
        writeDigitalPin(a, redPin, 0);
        writeDigitalPin(a, greenPin, 1);
        writeDigitalPin(a, buzzerPin, 0);
    end

    pause(0.5);
end
