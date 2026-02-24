using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Ports;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Media.Media3D;
using HelixToolkit.Wpf;

namespace TelemetryMonitor
{
    public partial class MainWindow : Window
    {
        private TelemetryPacket? latestPacket;
        private readonly object packetLock = new object();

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

        public MainWindow()
        {

            InitializeComponent();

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


        private void Serial_DataReceived(object sender, SerialDataReceivedEventArgs e)
        {

            try
            {
                int len = serial.BytesToRead;

                byte[] temp = new byte[len];

                serial.Read(temp, 0, len);


                foreach (byte b in temp)
                    rxBuffer.Add(b);


                ParseBuffer();
            }
            catch { }

        }
        private void StartLogButton_Click(object sender, RoutedEventArgs e)
        {

            try
            {

                string name =
                "log_" +
                DateTime.Now.ToString("yyyyMMdd_HHmmss")
                + ".csv";


                logFile = new StreamWriter(name);


                // CSV HEADER (MATLAB uyumlu)
                logFile.WriteLine("time,uptime,counter,ax_filt,ay_filt,az_filt,temp");


                isLogging = true;

                LogStatusText.Text = "Logging";

            }
            catch
            {

                LogStatusText.Text = "Error";

            }

        }

        private void StopLogButton_Click(object sender, RoutedEventArgs e)
        {

            isLogging = false;

            logFile?.Close();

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

        private void UiTimer_Tick(object? sendersender, EventArgs e)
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

            double pitch = Math.Atan2(-ay, az) * 180 / Math.PI;
            double roll = Math.Atan2(ax, Math.Sqrt(ay * ay + az * az)) * 180 / Math.PI;

            // 3D model
            rotPitch.Angle = pitch;
            rotRoll.Angle = roll;

            double scale = 4000;

            AccelArrow.Point2 =
                new Point3D(ax / scale,
                            ay / scale,
                            az / scale);

            // Sistem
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
                t.mems_x_filt.ToString("F2");

            AccelYFilteredText.Text =
                t.mems_y_filt.ToString("F2");

            AccelZFilteredText.Text =
                t.mems_z_filt.ToString("F2");


            // Temp
            TempRawText.Text =
                t.temp_raw.ToString();

            TempFilteredText.Text =
                t.temp_filt.ToString("F2");


            // Flags
            SensorFlagsText.Text =
                "0x" + t.sensor_flags.ToString("X2");

            DMAFlagsText.Text =
                "0x" + t.dma_flags.ToString("X2");

            SchedulerText.Text =
                "0x" + t.scheduler_flags.ToString("X2");


            // Performance
            LoopTimeText.Text =
                t.loop_time.ToString();

            LoopAvgText.Text =
                t.loop_avg.ToString();

            LoopMaxText.Text =
                t.loop_max.ToString();


            // CPU
            CpuText.Text =
                "%" + t.cpu_load.ToString("F1");
        }

        private void ParseBuffer()
        {

            while (rxBuffer.Count >= 6)
            {

                if (rxBuffer[0] != 0xAA || rxBuffer[1] != 0x55)
                {
                    rxBuffer.RemoveAt(0);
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
                    continue;

                TelemetryPacket? t = null;

                VersionPacket? v = null;

                CommDiagPacket? c = null;

                MCUDiagPacket? m = null;

                if (type == 0x10)
                {
                    t = PacketParser.ParseTelemetry(pkt);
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
                        MCUCpuText.Text = m.cpu_load.ToString();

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

                if (isLogging)
                {
                    if (t == null) return;
                    logFile.WriteLine(

                DateTime.Now.ToString("HH:mm:ss.fff") + "," +

                t.uptime + "," +

                t.counter + "," +

                t.mems_x_filt + "," +
                t.mems_y_filt + "," +
                t.mems_z_filt + "," +

                t.temp_filt + "," +

                t.cpu_load

                );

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