using System;

namespace TelemetryMonitor
{

    public class TelemetryPacket
    {

        public UInt32 uptime;

        public UInt32 counter;


        public Int16 mems_x_raw;
        public Int16 mems_y_raw;
        public Int16 mems_z_raw;


        public Int16 mems_x_filt;
        public Int16 mems_y_filt;
        public Int16 mems_z_filt;


        public Int16 temp_raw;
        public Int16 temp_filt;


        public byte sensor_flags;
        public byte dma_flags;
        public byte scheduler_flags;


        public UInt16 loop_time;
        public UInt16 loop_avg;
        public UInt16 loop_max;


        public UInt16 cpu_load;

    }

    public class VersionPacket
    {
        public byte major;
        public byte minor;
        public UInt16 build;
    }

    public class CommDiagPacket
    {
        public UInt32 tx_packet_count;
        public UInt32 rx_packet_count;
        public UInt32 tx_byte_count;
        public UInt32 rx_byte_count;
        public UInt32 header_error_count;
        public UInt32 crc_error_count;
    }
    public class MCUDiagPacket
    {
        public UInt32 uptime;
        public byte reset_reason;
        public UInt16 cpu_load;

        public UInt32[] task_run_count = new UInt32[7];
        public UInt16[] task_time_max_us = new UInt16[7];
        public UInt16[] task_time_avg_us = new UInt16[7];
    }



    public class PacketParser
    {
        public static VersionPacket ParseVersion(byte[] data)
        {
            VersionPacket pkt = new VersionPacket();

            int idx = 4;

            pkt.major = data[idx++];
            pkt.minor = data[idx++];

            pkt.build = BitConverter.ToUInt16(data, idx);
            idx+= 2;

            return pkt;
        }

        public static MCUDiagPacket ParseMCUDiag(byte[] data)
        {
            MCUDiagPacket pkt = new MCUDiagPacket();

            int idx = 4;   // header + type + len sonrası

            pkt.uptime = BitConverter.ToUInt32(data, idx);
            idx += 4;

            pkt.reset_reason = data[idx++];

            pkt.cpu_load = BitConverter.ToUInt16(data, idx);
            idx += 2;

            // --- Task Run Count ---
            for (int i = 0; i < 7; i++)
            {
                pkt.task_run_count[i] =
                    BitConverter.ToUInt32(data, idx);
                idx += 4;
            }

            // --- Task Max Time ---
            for (int i = 0; i < 7; i++)
            {
                pkt.task_time_max_us[i] =
                    BitConverter.ToUInt16(data, idx);
                idx += 2;
            }

            // --- Task Avg Time ---
            for (int i = 0; i < 7; i++)
            {
                pkt.task_time_avg_us[i] =
                    BitConverter.ToUInt16(data, idx);
                idx += 2;
            }

            return pkt;
        }

        public static CommDiagPacket ParseCommDiag(byte[] data)
        {
            CommDiagPacket pkt = new CommDiagPacket();

            int idx = 4;

            pkt.tx_packet_count =
                BitConverter.ToUInt32(data, idx);
            idx += 4;

            pkt.rx_packet_count =
                BitConverter.ToUInt32(data, idx);
            idx += 4;

            pkt.tx_byte_count =
                BitConverter.ToUInt32(data, idx);
            idx += 4;

            pkt.rx_byte_count =
                BitConverter.ToUInt32(data, idx);
            idx += 4;

            pkt.header_error_count =
                BitConverter.ToUInt32(data, idx);
            idx += 4;

            pkt.crc_error_count =
                BitConverter.ToUInt32(data, idx);

            return pkt;
        }

        public static TelemetryPacket ParseTelemetry(byte[] data)
        {
            TelemetryPacket pkt = new TelemetryPacket();

            int idx = 4;


            pkt.uptime = BitConverter.ToUInt32(data, idx);
            idx += 4;

            pkt.counter = BitConverter.ToUInt32(data, idx);
            idx += 4;


            pkt.mems_x_raw = BitConverter.ToInt16(data, idx);
            idx += 2;

            pkt.mems_y_raw = BitConverter.ToInt16(data, idx);
            idx += 2;

            pkt.mems_z_raw = BitConverter.ToInt16(data, idx);
            idx += 2;


            pkt.mems_x_filt = BitConverter.ToInt16(data, idx);
            idx += 2;

            pkt.mems_y_filt = BitConverter.ToInt16(data, idx);
            idx += 2;

            pkt.mems_z_filt = BitConverter.ToInt16(data, idx);
            idx += 2;


            pkt.temp_raw = BitConverter.ToInt16(data, idx);
            idx += 2;

            pkt.temp_filt = BitConverter.ToInt16(data, idx);
            idx += 2;


            pkt.sensor_flags = data[idx++];
            pkt.dma_flags = data[idx++];
            pkt.scheduler_flags = data[idx++];


            pkt.loop_time = BitConverter.ToUInt16(data, idx);
            idx += 2;

            pkt.loop_avg = BitConverter.ToUInt16(data, idx);
            idx += 2;

            pkt.loop_max = BitConverter.ToUInt16(data, idx);
            idx += 2;

            pkt.cpu_load = BitConverter.ToUInt16(data, idx);

            return pkt;

        }

    }

}