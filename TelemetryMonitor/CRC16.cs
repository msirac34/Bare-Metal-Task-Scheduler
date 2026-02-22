using System;

public class CRC16
{

    public static UInt16 Calculate(byte[] data, int offset, int length)
    {

        UInt16 crc = 0xFFFF;

        for (int i = offset; i < offset + length; i++)
        {

            crc ^= data[i];

            for (int j = 0; j < 8; j++)
            {

                if ((crc & 1) != 0)
                    crc = (UInt16)((crc >> 1) ^ 0xA001);

                else
                    crc >>= 1;

            }

        }

        return crc;

    }

}