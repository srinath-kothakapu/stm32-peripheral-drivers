// Renode's own SI70xx model sends only the two temperature bytes. The real sensor adds a checksum,
// and the driver checks it. This model sends it too, and can also send a wrong one.
using Antmicro.Renode.Logging;
using Antmicro.Renode.Peripherals.I2C;

namespace Antmicro.Renode.Peripherals.Sensors
{
    public class Si7021WithCrc : II2CPeripheral
    {
        public void Write(byte[] data)
        {
            if(data.Length > 0 && data[0] == 0xF3)
            {
                measured = true;
            }
            else
            {
                this.Log(LogLevel.Warning, "Command not supported by this model");
            }
        }

        public byte[] Read(int count = 1)
        {
            if(!measured)
            {
                return new byte[0];
            }
            measured = false;
            var raw = (ushort)((int)((Temperature + 46.85m) * 65536 / 175.72m) & 0xFFFC);
            var answer = new byte[] { (byte)(raw >> 8), (byte)raw, 0 };
            answer[2] = Crc(answer[0], answer[1]);
            if(DamageData)
            {
                answer[1] ^= 0x10;
            }
            return answer;
        }

        public void FinishTransmission()
        {
        }

        public void Reset()
        {
            measured = false;
        }

        public decimal Temperature { get; set; }
        public bool DamageData { get; set; }

        private static byte Crc(params byte[] data)
        {
            var crc = 0;
            foreach(var b in data)
            {
                crc ^= b;
                for(var i = 0; i < 8; i++)
                {
                    crc = (crc & 0x80) != 0 ? ((crc << 1) ^ 0x31) & 0xFF : (crc << 1) & 0xFF;
                }
            }
            return (byte)crc;
        }

        private bool measured;
    }
}
