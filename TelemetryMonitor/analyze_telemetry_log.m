%% analyze_telemetry_log.m
% Telemetry offline analysis (timing + performance + filtering)
% - Reads TSV/CSV log exported by TelemetryMonitor
% - Validates 50 Hz timing, jitter, drift, packet loss
% - Plots raw vs filtered signals, CPU load and loop times
% - Produces summary metrics for the final report

clear; clc; close all;

%% ---------------- USER SETTINGS ----------------
logFile = "log_20260302_084557.tsv";   % <-- change this
delimiter = '\t';                      % '\t' for TSV, ';' for semicolon CSV

% If you logged values in raw units and you know scale factors, set them here:
% Example: if raw accel is in LSB and you want "g", set accelScale = 1/16384 etc.
accelScale = 1.0;   % keep 1.0 if you want to stay in logged units
tempScale  = 1.0;   % temp already in degC if you logged temp_c

% Thresholds for detecting communication gaps (ms)
gapThresholdMs = 40;       % >40 ms at 50 Hz indicates missing frames or gap
bigGapThresholdMs = 200;   % classify large disruptions

%% ---------------- IMPORT ----------------
opts = detectImportOptions(logFile, "FileType","text", "Delimiter", delimiter);
T = readtable(logFile, opts);

fprintf("Loaded file: %s\n", logFile);
fprintf("Rows: %d\n\n", height(T));

%% ---------------- COLUMN NORMALIZATION ----------------
% Adjust these if your header names differ.
% Required: uptime_ms, counter, ax_raw, ay_raw, az_raw, ax_filt, ay_filt, az_filt,
%           temp_c, cpu_percent, loop_time_us, loop_avg_us, loop_max_us
% Optional: pc_crc_fail, pc_header_drop, sensor_flags, dma_flags, scheduler_flags

requiredCols = ["uptime_ms","counter","ax_raw","ay_raw","az_raw","ax_filt","ay_filt","az_filt", ...
                "temp_c","cpu_percent","loop_time_us","loop_avg_us","loop_max_us"];

missing = requiredCols(~ismember(requiredCols, string(T.Properties.VariableNames)));
if ~isempty(missing)
    fprintf("Missing columns detected:\n");
    disp(missing');
    error("Fix header/column names or update requiredCols mapping.");
end

% Convert to double for safe math
t_ms   = double(T.uptime_ms);
ctr    = double(T.counter);

ax_raw  = double(T.ax_raw)  * accelScale;
ay_raw  = double(T.ay_raw)  * accelScale;
az_raw  = double(T.az_raw)  * accelScale;

ax_filt = double(T.ax_filt) * accelScale;
ay_filt = double(T.ay_filt) * accelScale;
az_filt = double(T.az_filt) * accelScale;

temp_c = double(T.temp_c) * tempScale;

cpu = double(T.cpu_percent);
loop_time_us = double(T.loop_time_us);
loop_avg_us  = double(T.loop_avg_us);
loop_max_us  = double(T.loop_max_us);

%% ---------------- TIMING ANALYSIS (50 Hz) ----------------
dt_ms  = diff(t_ms);
dctr   = diff(ctr);

dur_s = (t_ms(end) - t_ms(1)) / 1000.0;
expected_samples = dur_s * 50;

fprintf("=== Timing summary ===\n");
fprintf("MCU duration: %.1f s (%.2f hours)\n", dur_s, dur_s/3600);
fprintf("Expected samples @50Hz: %.0f | Actual: %d\n", expected_samples, height(T));

fprintf("dt_ms all: mean=%.3f  std=%.3f  min=%.3f  max=%.3f\n", ...
    mean(dt_ms), std(dt_ms), min(dt_ms), max(dt_ms));
fprintf("Jitter p2p (all): %.3f ms\n", max(dt_ms) - min(dt_ms));

% Packet loss estimate via counter jumps
lossEvents = sum(dctr > 1);
lossTotal  = sum(dctr(dctr > 1) - 1);
fprintf("Counter jump events: %d\n", lossEvents);
fprintf("Total lost packets (estimated): %d\n", lossTotal);

lossRate = 100.0 * lossTotal / max(1, (expected_samples));
fprintf("Estimated loss rate: %.4f %%\n", lossRate);

% "Clean" jitter excluding counter jumps
mask_ok = (dctr == 1);
dt_ok = dt_ms(mask_ok);

fprintf("\n=== Timing without loss (dctr==1) ===\n");
fprintf("dt_ok: mean=%.3f  std=%.3f  min=%.3f  max=%.3f\n", ...
    mean(dt_ok), std(dt_ok), min(dt_ok), max(dt_ok));
fprintf("Jitter p2p (clean): %.3f ms\n", max(dt_ok) - min(dt_ok));

% Identify gap indices
gapIdx = find(dt_ms > gapThresholdMs);        % indices refer to dt between i and i+1
bigGapIdx = find(dt_ms > bigGapThresholdMs);

fprintf("\nGap events (dt > %d ms): %d\n", gapThresholdMs, numel(gapIdx));
fprintf("Big gap events (dt > %d ms): %d\n", bigGapThresholdMs, numel(bigGapIdx));

%% ---------------- PERFORMANCE ANALYSIS ----------------
fprintf("\n=== Performance summary ===\n");
fprintf("CPU: mean=%.3f %%  max=%.3f %%\n", mean(cpu), max(cpu));
fprintf("Loop time (us): mean=%.2f  max=%.2f\n", mean(loop_time_us), max(loop_time_us));
fprintf("Loop avg  (us): mean=%.2f  max=%.2f\n", mean(loop_avg_us),  max(loop_avg_us));
fprintf("Loop max  (us): mean=%.2f  max=%.2f\n", mean(loop_max_us),  max(loop_max_us));

%% ---------------- FILTERING ANALYSIS ----------------
% Compare raw vs filtered in frequency domain-ish via RMS of high-frequency component
% Here we approximate "noise reduction" by std deviation after removing slow trend.
% (Simple, report-friendly metric)
rawMag  = sqrt(ax_raw.^2  + ay_raw.^2  + az_raw.^2);
filtMag = sqrt(ax_filt.^2 + ay_filt.^2 + az_filt.^2);

% Detrend to focus on noise component
rawMag_d  = detrend(rawMag);
filtMag_d = detrend(filtMag);

noiseStdRaw  = std(rawMag_d);
noiseStdFilt = std(filtMag_d);

fprintf("\n=== Filtering summary ===\n");
fprintf("Accel |a| detrended std: raw=%.3f  filt=%.3f  (improvement x%.2f)\n", ...
    noiseStdRaw, noiseStdFilt, noiseStdRaw/max(noiseStdFilt,1e-12));

%% ---------------- PLOTS ----------------
t_s = (t_ms - t_ms(1)) / 1000.0;

% 1) Timing plot (dt over time)
figure;
plot(t_s(2:end), dt_ms);
xlabel("Time (s)");
ylabel("dt between samples (ms)");
grid on;
title("Telemetry timing (dt) over time");
hold on;
yline(20, '--');  % expected 50Hz period
hold off;

% 2) Histogram of clean dt
figure;
histogram(dt_ok, 100);
xlabel("dt (ms) [dctr==1]");
ylabel("Count");
grid on;
title("Histogram of dt (clean, no packet loss)");

% 3) Accel raw vs filtered (short window for readability)
% Plot first N seconds to show filter effect clearly
Nsec = 30;
Nwin = find(t_s <= Nsec, 1, "last");
if isempty(Nwin), Nwin = min(5000, height(T)); end

figure;
plot(t_s(1:Nwin), ax_raw(1:Nwin)); hold on;
plot(t_s(1:Nwin), ax_filt(1:Nwin));
xlabel("Time (s)"); ylabel("Ax");
grid on; title("Ax raw vs filtered (first window)");
legend("raw","filtered");

figure;
plot(t_s(1:Nwin), ay_raw(1:Nwin)); hold on;
plot(t_s(1:Nwin), ay_filt(1:Nwin));
xlabel("Time (s)"); ylabel("Ay");
grid on; title("Ay raw vs filtered (first window)");
legend("raw","filtered");

figure;
plot(t_s(1:Nwin), az_raw(1:Nwin)); hold on;
plot(t_s(1:Nwin), az_filt(1:Nwin));
xlabel("Time (s)"); ylabel("Az");
grid on; title("Az raw vs filtered (first window)");
legend("raw","filtered");

figure;
plot(t_s(1:Nwin), rawMag(1:Nwin)); hold on;
plot(t_s(1:Nwin), filtMag(1:Nwin));
xlabel("Time (s)"); ylabel("|a|");
grid on; title("|a| raw vs filtered (first window)");
legend("raw","filtered");

% 4) CPU load
figure;
plot(t_s, cpu);
xlabel("Time (s)"); ylabel("CPU (%)");
grid on; title("CPU Load over time");

% 5) Loop times
figure;
plot(t_s, loop_time_us); hold on;
plot(t_s, loop_avg_us);
plot(t_s, loop_max_us);
xlabel("Time (s)"); ylabel("Loop time (us)");
grid on; title("Main loop timing metrics");
legend("loop_time","loop_avg","loop_max");

% 6) Temperature
figure;
plot(t_s, temp_c);
xlabel("Time (s)"); ylabel("Temperature (C)");
grid on; title("Temperature over time");

%% ---------------- GAP TABLE (report-friendly) ----------------
% Create a table of major gaps with estimated lost packets
if ~isempty(gapIdx)
    gapStartUptime = t_ms(gapIdx);       % uptime at sample i
    gapDt          = dt_ms(gapIdx);      % dt between i and i+1
    gapLost        = max(0, dctr(gapIdx) - 1);

    GapTable = table( ...
    gapStartUptime/1000.0, gapDt, gapLost, ...
    'VariableNames', {'uptime_s','dt_ms','lost_packets'} ...
);

    % Show first few
    fprintf("\nTop gap events (first 10):\n");
    disp(GapTable(1:min(10,height(GapTable)),:));

    % Optionally save gap table
    writetable(GapTable, "gap_events.csv");
    fprintf("Saved gap_events.csv\n");
end

%% ---------------- SUMMARY FILE (for report) ----------------
Summary = table( ...
    height(T), dur_s, expected_samples, ...
    mean(dt_ms), std(dt_ms), min(dt_ms), max(dt_ms), ...
    mean(dt_ok), std(dt_ok), min(dt_ok), max(dt_ok), ...
    lossEvents, lossTotal, lossRate, ...
    mean(cpu), max(cpu), ...
    mean(loop_time_us), max(loop_time_us), ...
    noiseStdRaw, noiseStdFilt, noiseStdRaw/max(noiseStdFilt,1e-12), ...
    'VariableNames', {'rows','duration_s','expected_samples', ...
                      'dt_mean_all','dt_std_all','dt_min_all','dt_max_all', ...
                      'dt_mean_clean','dt_std_clean','dt_min_clean','dt_max_clean', ...
                      'loss_events','lost_packets','loss_rate_percent', ...
                      'cpu_mean','cpu_max', ...
                      'loop_time_mean_us','loop_time_max_us', ...
                      'noise_std_raw','noise_std_filt','noise_improvement_x'} ...
);

writetable(Summary, "summary_metrics.csv");
fprintf("Saved summary_metrics.csv\n");

