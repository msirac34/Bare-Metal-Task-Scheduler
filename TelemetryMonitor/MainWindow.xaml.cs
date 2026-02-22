using System;
using System.IO.Ports;
using System.Windows;
using System.Collections.Generic;

namespace TelemetryMonitor
{
    public partial class MainWindow : Window
    {

        private SerialPort serial = new SerialPort();

        private List<byte> rxBuffer = new List<byte>();


        public MainWindow()
        {

            InitializeComponent();

            serial.PortName = "COM3";
            serial.BaudRate = 115200;

            serial.DataReceived += Serial_DataReceived;

            serial.Open();

            LogBox.AppendText("Serial Açıldı\n");

        }


        private void Serial_DataReceived(object sender, SerialDataReceivedEventArgs e)
        {

            int len = serial.BytesToRead;

            byte[] temp = new byte[len];

            serial.Read(temp, 0, len);


            foreach (byte b in temp)
                rxBuffer.Add(b);


            ParseBuffer();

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


                if (type == 0x10)
                {

                    var t = PacketParser.Parse(pkt);
                    byte data_len = pkt[3];

                    UInt16 received_crc =
                    BitConverter.ToUInt16(pkt, 4 + data_len);

                    UInt16 calc_crc =
                    CRC16.Calculate(pkt, 2, data_len + 2);

                    Dispatcher.Invoke(() =>
                    {

                        LogBox.AppendText(

$@"================ TELEMETRY ================
CRC RX:{received_crc:X4} CALC:{calc_crc:X4}

Uptime              : {t.uptime} ms
Counter             : {t.counter}

MEMS RAW
   X : {t.mems_x_raw}
   Y : {t.mems_y_raw}
   Z : {t.mems_z_raw}

MEMS FILTERED
   X : {t.mems_x_filt}
   Y : {t.mems_y_filt}
   Z : {t.mems_z_filt}

TEMP
   Raw     : {t.temp_raw}
   Filter  : {t.temp_filt}

FLAGS
   Sensor  : {t.sensor_flags}
   DMA     : {t.dma_flags}
   Sched   : {t.scheduler_flags}

LOOP TIME
   Last : {t.loop_time}
   Avg  : {t.loop_avg}
   Max  : {t.loop_max}

CPU LOAD           : %{t.cpu_load}

===========================================

");

                        LogBox.ScrollToEnd();

                    });

                }

            }

        }

    }
}