using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.IO;
using System.IO.Ports;
using System.Net.Sockets;
using System.Text;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Media.Media3D;
using HelixToolkit.Wpf;
using LiveChartsCore;
using LiveChartsCore.Defaults;
using LiveChartsCore.SkiaSharpView;
using LiveChartsCore.SkiaSharpView.Painting;
using SkiaSharp;
using System.Globalization;
using System.Text;


namespace TelemetryMonitor
{
    public partial class MainWindow : Window
    {

        private readonly object logLock = new object();
        private int _logLineCount = 0;
        private const int LOG_FLUSH_EVERY_N_LINES = 50;

        private readonly object rxLock = new object();

        private const int CHART_WINDOW = 300;
        private readonly ObservableCollection<ObservablePoint> _ax = new();
        private readonly ObservableCollection<ObservablePoint> _ay = new();
        private readonly ObservableCollection<ObservablePoint> _az = new();
        private readonly ObservableCollection<ObservablePoint> _amag = new();
        private long _xIndex = 0;

        private TelemetryPacket? latestPacket;
        private readonly object packetLock = new object();
        private const double INSTANT_RANGE = 32768.0;

        private bool isLogging = false;

        private StreamWriter logFile = null!;

        private SerialPort serial = new SerialPort();

        private List<byte> rxBuffer = new List<byte>();

        AxisAngleRotation3D rotPitch = new AxisAngleRotation3D( new Vector3D(1, 0, 0), 0);

        AxisAngleRotation3D rotRoll = new AxisAngleRotation3D( new Vector3D(0, 1, 0), 0);

        AxisAngleRotation3D rotFix =
    new AxisAngleRotation3D(new Vector3D(0, 0, 1), 0);

        Transform3DGroup planeGroup = new Transform3DGroup();

        private Model3D planeOriginalModel = null!;

        private long _crcFailCount = 0;
        private long _headerDropCount = 0;


        public MainWindow()
        {

            InitializeComponent();

            AxPosFill.Background = Brushes.RoyalBlue;
            AxNegFill.Background = Brushes.RoyalBlue;
            AyPosFill.Background = Brushes.OrangeRed;
            AyNegFill.Background = Brushes.OrangeRed;
            AzPosFill.Background = Brushes.SeaGreen;
            AzNegFill.Background = Brushes.SeaGreen;

            // Series
            AccelChart.Series = new ISeries[]
            {
    new LineSeries<ObservablePoint> { Name="Ax", Values=_ax, GeometrySize=0 },
    new LineSeries<ObservablePoint> { Name="Ay", Values=_ay, GeometrySize=0 },
    new LineSeries<ObservablePoint> { Name="Az", Values=_az, GeometrySize=0 },
            };

            AccelMagChart.Series = new ISeries[]
            {
    new LineSeries<ObservablePoint> { Name="|a|", Values=_amag, GeometrySize=0}
            };

            var xAxis1 = new Axis
            {
                LabelsPaint = new SolidColorPaint(SKColors.DimGray),
                TextSize = 9
            };
            var yAxis1 = new Axis
            {
                LabelsPaint = new SolidColorPaint(SKColors.DimGray),
                TextSize = 9
            };

            var xAxis2 = new Axis
            {
                LabelsPaint = new SolidColorPaint(SKColors.DimGray),
                TextSize = 9
            };
            var yAxis2 = new Axis
            {
                LabelsPaint = new SolidColorPaint(SKColors.DimGray),
                TextSize = 9
            };

            AccelChart.XAxes = new[] { xAxis1 };
            AccelChart.YAxes = new[] { yAxis1 };
            AccelMagChart.XAxes = new[] { xAxis2 };
            AccelMagChart.YAxes = new[] { yAxis2 };

            AccelChart.ZoomMode = LiveChartsCore.Measure.ZoomAndPanMode.None;
            AccelMagChart.ZoomMode = LiveChartsCore.Measure.ZoomAndPanMode.None;

            for (int i = 0; i < 50; i++)
            {
                _ax.Add(new ObservablePoint(i, 0));
                _ay.Add(new ObservablePoint(i, 0));
                _az.Add(new ObservablePoint(i, 0));
                _amag.Add(new ObservablePoint(i, 0));
                _xIndex = i + 1;
            }

            ModelImporter importer = new ModelImporter();

            var model = importer.Load("11803_Airplane_v1_l1.obj");

            if (model == null)
            {
                throw new InvalidOperationException("Model yüklenemedi.");
            }

            planeOriginalModel = model;
            PlaneModel.Content = planeOriginalModel;

            rotFix.Angle = -90;

            planeGroup.Children.Clear();

            planeGroup.Children.Add(new RotateTransform3D(rotFix));

            planeGroup.Children.Add(
                new RotateTransform3D(rotPitch));

            planeGroup.Children.Add(
                new RotateTransform3D(rotRoll));

            planeGroup.Children.Add(
                new ScaleTransform3D(0.01, 0.01, 0.01));

            PlaneModel.Transform =
                planeGroup;

            serial.PortName = "COM6";
            serial.BaudRate = 115200;

            serial.DataReceived += Serial_DataReceived;

            var uiTimer = new System.Windows.Threading.DispatcherTimer();
            uiTimer.Interval = TimeSpan.FromMilliseconds(200); // 5 Hz
            uiTimer.Tick += UiTimer_Tick;
            uiTimer.Start();
        }

        private void ConnectButton_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                if (!serial.IsOpen)
                {
                    serial.Open();

                    LogStatusText.Text = "Connected";
                }
            }
            catch
            {
                LogStatusText.Text = "Connect Error";
            }
        }

        private void DisconnectButton_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                if (serial.IsOpen)
                {
                    serial.Close();
                    LogStatusText.Text = "Disconnected";
                }
            }
            catch
            {
            }
        }

        private void SendPacket(byte type)
        {
            byte[] pkt = new byte[6];

            pkt[0] = 0xAA;
            pkt[1] = 0x55;
            pkt[2] = type;
            pkt[3] = 0;

            UInt16 crc = CRC16.Calculate(pkt, 2, 2);

            pkt[4] = (byte)(crc & 0xFF);
            pkt[5] = (byte)(crc >> 8);

            serial.Write(pkt, 0, pkt.Length);
        }

        private void VersionButton_Click(object sender, RoutedEventArgs e)
        {
            SendPacket(0x01);
        }

        private void CommDiagButton_Click(object sender, RoutedEventArgs e)
        {
            SendPacket(0x02);
        }

        private void MCUDiagButton_Click(object sender, RoutedEventArgs e)
        {
            SendPacket(0x03);
        }

        private void AlarmClearButton_Click(object sender, RoutedEventArgs e)
        {
            SendPacket(0x04);
        }


        private void Serial_DataReceived(object sender, SerialDataReceivedEventArgs e)
        {

            try
            {

                int len = serial.BytesToRead;

                byte[] temp = new byte[len];

                serial.Read(temp, 0, len);


                lock (rxLock)
                {
                    foreach (byte b in temp) rxBuffer.Add(b);
                    ParseBuffer();
                }
            }
            catch { }

        }
        private void StartLogButton_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                string name = "log_" + DateTime.Now.ToString("yyyyMMdd_HHmmss") + ".tsv";

                lock (logLock)
                {
                    if (logFile != null)
                    {
                        logFile.Flush();
                        logFile.Dispose();
                        logFile = null!;
                    }

                    logFile = new StreamWriter(name, false, new UTF8Encoding(false))
                    {
                        AutoFlush = false
                    };

                    logFile.WriteLine(
                        "uptime_ms\tcounter\t" +
                        "ax_raw\tay_raw\taz_raw\tax_filt\tay_filt\taz_filt\t" +
                        "temp_raw\ttemp_c\t" +
                        "sensor_flags\tdma_flags\tscheduler_flags\t" +
                        "loop_time_us\tloop_avg_us\tloop_max_us\t" +
                        "cpu_percent\t" +
                        "pc_crc_fail\tpc_header_drop"
                    );

                    _logLineCount = 0;
                    isLogging = true;
                }

                LogStatusText.Text = "Logging";
            }
            catch
            {
                LogStatusText.Text = "Error";
            }
        }

        private void StopLogButton_Click(object sender, RoutedEventArgs e)
        {
            lock (logLock)
            {
                isLogging = false;

                if (logFile != null)
                {
                    try
                    {
                        logFile.Flush();
                        logFile.Dispose();
                    }
                    catch { }
                    finally
                    {
                        logFile = null!;
                    }
                }
            }

            LogStatusText.Text = "Stopped";
        }

        private void ToggleAircraft_Checked(object sender, RoutedEventArgs e)
        {
            if (ToggleAircraft.IsChecked == true)
                PlaneModel.Content = planeOriginalModel;
            else
                PlaneModel.Content = null;
        }

        private void ToggleAccel_Checked(object sender, RoutedEventArgs e)
        {
            if (ToggleAccel.IsChecked == true)
                AccelArrow.Visible = true;
            else
                AccelArrow.Visible = false;
        }

        private void AppendSample(double ax, double ay, double az)
        {
            double amag = Math.Sqrt(ax * ax + ay * ay + az * az);

            _ax.Add(new ObservablePoint(_xIndex, ax));
            _ay.Add(new ObservablePoint(_xIndex, ay));
            _az.Add(new ObservablePoint(_xIndex, az));
            _amag.Add(new ObservablePoint(_xIndex, amag));
            _xIndex++;

            while (_ax.Count > CHART_WINDOW) _ax.RemoveAt(0);
            while (_ay.Count > CHART_WINDOW) _ay.RemoveAt(0);
            while (_az.Count > CHART_WINDOW) _az.RemoveAt(0);
            while (_amag.Count > CHART_WINDOW) _amag.RemoveAt(0);
        }

        private void UpdateInstantBars(double ax, double ay, double az)
        {
            SetSignedBar(ax, AxNegFill, AxPosFill, AxNowText);
            SetSignedBar(ay, AyNegFill, AyPosFill, AyNowText);
            SetSignedBar(az, AzNegFill, AzPosFill, AzNowText);
        }

        private void SetSignedBar(double v, FrameworkElement negFill, FrameworkElement posFill, TextBlock text)
        {
            if (v > INSTANT_RANGE) v = INSTANT_RANGE;
            if (v < -INSTANT_RANGE) v = -INSTANT_RANGE;

            double ratio = Math.Abs(v) / INSTANT_RANGE;

            if (negFill.Parent is Grid g && g.ColumnDefinitions.Count >= 3)
            {
                double halfWidth = g.ColumnDefinitions[0].ActualWidth;

                double w = halfWidth * ratio;

                if (v < 0)
                {
                    negFill.Width = w;
                    posFill.Width = 0;
                }
                else if (v > 0)
                {
                    negFill.Width = 0;
                    posFill.Width = w;
                }
                else
                {
                    negFill.Width = 0;
                    posFill.Width = 0;
                }
            }

            text.Text = v.ToString("F0");
        }

        private void UiTimer_Tick(object? sender, EventArgs e)
        {
            TelemetryPacket t;

            lock (packetLock)
            {
                if (latestPacket == null)
                    return;

                t = latestPacket;
            }

            if (t == null) return;

            double ax = t.mems_x_filt;
            double ay = t.mems_y_filt;
            double az = t.mems_z_filt;

            AppendSample(ax, ay, az);

            UpdateInstantBars(ax, ay, az);

            double pitch = Math.Atan2(-ay, az) * 180 / Math.PI;
            double roll = Math.Atan2(ax, Math.Sqrt(ay * ay + az * az)) * 180 / Math.PI;

            // 3D model
            rotPitch.Angle = pitch;
            rotRoll.Angle = roll;

            double scale = 4000; // For UI purposes, scale the accel vector down to a reasonable length

            AccelArrow.Point2 =
                new Point3D(ax / scale,
                            ay / scale,
                            az / scale);

            UptimeText.Text =
                t.uptime + " ms";

            CounterText.Text =
                t.counter.ToString();


            // Accel RAW
            AccelXRawText.Text =
                t.mems_x_raw.ToString();

            AccelYRawText.Text =
                t.mems_y_raw.ToString();

            AccelZRawText.Text =
                t.mems_z_raw.ToString();


            // Accel FILTERED
            AccelXFilteredText.Text =
                t.mems_x_filt.ToString();

            AccelYFilteredText.Text =
                t.mems_y_filt.ToString();

            AccelZFilteredText.Text =
                t.mems_z_filt.ToString();


            // Temp
            TempRawText.Text =
                (t.temp_raw).ToString();

            TempFilteredText.Text =
                (t.temp_filt / 100.0).ToString("F2");


            // Flags
            SensorFlagsText.Text =
                "0x" + t.sensor_flags.ToString("X2");

            DMAFlagsText.Text =
                "0x" + t.dma_flags.ToString("X2");

            SchedulerText.Text =
                "0x" + t.scheduler_flags.ToString("X2");


            // Performance
            LoopTimeText.Text =
                (t.loop_time / 1000.0).ToString("F2");

            LoopAvgText.Text =
                (t.loop_avg / 1000.0).ToString("F2");

            LoopMaxText.Text =
                (t.loop_max / 1000.0).ToString("F2");


            // CPU
            CpuText.Text =
                "%" + (t.cpu_load/100.0).ToString("F2");

            CrcFailUiText.Text = _crcFailCount.ToString();
            HeaderDropUiText.Text = _headerDropCount.ToString();
        }

        private void ParseBuffer()
        {

            while (rxBuffer.Count >= 6)
            {

                if (rxBuffer[0] != 0xAA || rxBuffer[1] != 0x55)
                {
                    rxBuffer.RemoveAt(0);
                    _headerDropCount++;
                    continue;
                }

                byte type = rxBuffer[2];

                byte len = rxBuffer[3];

                int packetSize = 4 + len + 2;


                if (rxBuffer.Count < packetSize)
                    return;


                byte[] pkt = rxBuffer.GetRange(0, packetSize).ToArray();

                rxBuffer.RemoveRange(0, packetSize);

                UInt16 received_crc = BitConverter.ToUInt16(pkt, 4 + len);

                UInt16 calc_crc = CRC16.Calculate(pkt, 2, len + 2);

                if (received_crc != calc_crc)
                {
                    _crcFailCount++;
                    continue;
                }

                TelemetryPacket? t = null;

                VersionPacket? v = null;

                CommDiagPacket? c = null;

                MCUDiagPacket? m = null;

                if (type == 0x10)
                {
                    t = PacketParser.ParseTelemetry(pkt);

                    if (isLogging && t != null)
                    {
                        var ic = CultureInfo.InvariantCulture;
                        string sep = "\t";

                        string line =
                            t.uptime.ToString(ic) + sep +
                            t.counter.ToString(ic) + sep +

                            t.mems_x_raw.ToString(ic) + sep +
                            t.mems_y_raw.ToString(ic) + sep +
                            t.mems_z_raw.ToString(ic) + sep +

                            t.mems_x_filt.ToString(ic) + sep +
                            t.mems_y_filt.ToString(ic) + sep +
                            t.mems_z_filt.ToString(ic) + sep +

                            t.temp_raw.ToString(ic) + sep +
                            (t.temp_filt / 100.0).ToString("F2", ic) + sep +

                            t.sensor_flags.ToString(ic) + sep +
                            t.dma_flags.ToString(ic) + sep +
                            t.scheduler_flags.ToString(ic) + sep +

                            t.loop_time.ToString(ic) + sep +
                            t.loop_avg.ToString(ic) + sep +
                            t.loop_max.ToString(ic) + sep +

                            (t.cpu_load / 100.0).ToString("F2", ic) + sep +

                            _crcFailCount.ToString(ic) + sep +
                            _headerDropCount.ToString(ic);

                        lock (logLock)
                        {
                            if (isLogging && logFile != null)
                            {
                                logFile.WriteLine(line);
                                _logLineCount++;
                                if (_logLineCount % 50 == 0)
                                    logFile.Flush();
                            }
                        }
                    }
                }
                else if (type == 0x81)
                {
                    v = PacketParser.ParseVersion(pkt);

                    Dispatcher.Invoke(() =>
                    {
                        VersionMajorText.Text = v.major.ToString();
                        VersionMinorText.Text = v.minor.ToString();
                        VersionBuildText.Text = v.build.ToString();
                    });
                }
                else if (type == 0x82)
                {
                    c = PacketParser.ParseCommDiag(pkt);

                    Dispatcher.Invoke(() =>
                    {
                        TxPacketText.Text = c.tx_packet_count.ToString();
                        RxPacketText.Text = c.rx_packet_count.ToString();
                        TxByteText.Text = c.tx_byte_count.ToString();
                        RxByteText.Text = c.rx_byte_count.ToString();
                        HeaderErrorText.Text = c.header_error_count.ToString();
                        CrcErrorText.Text = c.crc_error_count.ToString();
                    });
                    
                }
                else if (type == 0x83)
                {
                    m = PacketParser.ParseMCUDiag(pkt);

                    Dispatcher.Invoke(() =>
                    {
                        MCUUptimeText.Text = m.uptime.ToString();
                        MCUResetText.Text = m.reset_reason.ToString();
                        MCUCpuText.Text = "%" + (m.cpu_load / 100.0).ToString("F2");

                        Task1HzCountText.Text = m.task_run_count[0].ToString();
                        Task5HzCountText.Text = m.task_run_count[1].ToString();
                        Task10HzCountText.Text = m.task_run_count[2].ToString();
                        Task20HzCountText.Text = m.task_run_count[3].ToString();
                        Task50HzCountText.Text = m.task_run_count[4].ToString();
                        Task100HzCountText.Text = m.task_run_count[5].ToString();
                        Task200HzCountText.Text = m.task_run_count[6].ToString();

                        Task1HzMaxText.Text = m.task_time_max_us[0].ToString();
                        Task5HzMaxText.Text = m.task_time_max_us[1].ToString();
                        Task10HzMaxText.Text = m.task_time_max_us[2].ToString();
                        Task20HzMaxText.Text = m.task_time_max_us[3].ToString();
                        Task50HzMaxText.Text = m.task_time_max_us[4].ToString();
                        Task100HzMaxText.Text = m.task_time_max_us[5].ToString();
                        Task200HzMaxText.Text = m.task_time_max_us[6].ToString();

                        Task1HzAvgText.Text = m.task_time_avg_us[0].ToString();
                        Task5HzAvgText.Text = m.task_time_avg_us[1].ToString();
                        Task10HzAvgText.Text = m.task_time_avg_us[2].ToString();
                        Task20HzAvgText.Text = m.task_time_avg_us[3].ToString();
                        Task50HzAvgText.Text = m.task_time_avg_us[4].ToString();
                        Task100HzAvgText.Text = m.task_time_avg_us[5].ToString();
                        Task200HzAvgText.Text = m.task_time_avg_us[6].ToString();
                    });
                }
                if (type == 0x10 && received_crc == calc_crc)
                {
                    lock (packetLock)
                    {
                        latestPacket = t;
                    }
                }

            }

        }

    }
}