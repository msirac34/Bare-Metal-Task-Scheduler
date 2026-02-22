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



    public class PacketParser
    {

        public static TelemetryPacket Parse(byte[] data)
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