using System.Globalization;
using System.Text;
using LibreHardwareMonitor.Hardware;

internal static class Program
{
    private const int SampleIntervalMilliseconds = 750;

    private static async Task<int> Main()
    {
        Console.OutputEncoding = new UTF8Encoding(false);
        var computer = new Computer
        {
            IsCpuEnabled = true,
            IsGpuEnabled = true
        };

        computer.Open();
        try
        {
            Task<string?> stopRequest = Task.Run(() => Console.In.ReadLine());
            while (true)
            {
                foreach (IHardware hardware in computer.Hardware)
                    UpdateTree(hardware);

                WriteSnapshot(computer.Hardware);
                await Console.Out.FlushAsync();

                if (await Task.WhenAny(stopRequest, Task.Delay(SampleIntervalMilliseconds)) == stopRequest)
                    break;
            }
        }
        finally
        {
            computer.Close();
        }

        return 0;
    }

    private static IEnumerable<IHardware> Descendants(IHardware hardware)
    {
        yield return hardware;
        foreach (IHardware subHardware in hardware.SubHardware)
        {
            foreach (IHardware descendant in Descendants(subHardware))
                yield return descendant;
        }
    }

    private static void UpdateTree(IHardware hardware)
    {
        hardware.Update();
        foreach (IHardware subHardware in hardware.SubHardware)
            UpdateTree(subHardware);
    }

    private static void WriteSnapshot(IEnumerable<IHardware> hardware)
    {
        IHardware[] all = hardware.SelectMany(Descendants).ToArray();
        IEnumerable<ISensor> cpuSensors = all
            .Where(item => item.HardwareType == HardwareType.Cpu)
            .SelectMany(item => item.Sensors);

        Console.WriteLine("B");
        Console.WriteLine($"C\t{Format(SelectTemperature(cpuSensors, true))}");

        foreach (IHardware gpu in all.Where(IsGpu))
        {
            GpuVendor vendor = GetVendor(gpu.HardwareType);
            IEnumerable<ISensor> sensors = Descendants(gpu).SelectMany(item => item.Sensors);
            string name = gpu.Name.Replace('\t', ' ').Replace('\r', ' ').Replace('\n', ' ').Trim();
            Console.WriteLine($"G\t{(uint)vendor:X4}\t{name}\t{Format(SelectLoad(sensors))}\t{Format(SelectTemperature(sensors, false))}");
        }

        Console.WriteLine("E");
    }

    private static bool IsGpu(IHardware hardware) =>
        hardware.HardwareType is HardwareType.GpuNvidia or HardwareType.GpuAmd or HardwareType.GpuIntel;

    private static GpuVendor GetVendor(HardwareType type) => type switch
    {
        HardwareType.GpuNvidia => GpuVendor.Nvidia,
        HardwareType.GpuAmd => GpuVendor.Amd,
        HardwareType.GpuIntel => GpuVendor.Intel,
        _ => GpuVendor.Unknown
    };

    private enum GpuVendor : uint
    {
        Unknown = 0,
        Intel = 0x8086,
        Amd = 0x1002,
        Nvidia = 0x10DE
    }

    private static float? SelectTemperature(IEnumerable<ISensor> sensors, bool cpu)
    {
        var candidates = sensors
            .Where(sensor => sensor.SensorType == SensorType.Temperature &&
                sensor.Value is float value && float.IsFinite(value) && value > 0 && value <= 150)
            .Select(sensor => new { sensor.Name, Value = sensor.Value!.Value })
            .ToArray();

        if (candidates.Length == 0)
            return null;

        int Priority(string name)
        {
            if (cpu)
            {
                if (name.Contains("CPU Package", StringComparison.OrdinalIgnoreCase)) return 10;
                if (name.Contains("Tctl/Tdie", StringComparison.OrdinalIgnoreCase)) return 9;
                if (name.Contains("CPU Die", StringComparison.OrdinalIgnoreCase)) return 8;
                if (name.Contains("Core Max", StringComparison.OrdinalIgnoreCase)) return 7;
                if (name.Contains("Core", StringComparison.OrdinalIgnoreCase)) return 5;
                return 0;
            }

            if (name.Contains("GPU Core", StringComparison.OrdinalIgnoreCase)) return 10;
            if (name.Contains("GPU Temperature", StringComparison.OrdinalIgnoreCase)) return 9;
            if (name.Contains("Core", StringComparison.OrdinalIgnoreCase) &&
                !name.Contains("Hot Spot", StringComparison.OrdinalIgnoreCase)) return 8;
            if (name.Contains("Hot Spot", StringComparison.OrdinalIgnoreCase)) return 4;
            return 0;
        }

        return candidates
            .OrderByDescending(candidate => Priority(candidate.Name))
            .ThenByDescending(candidate => candidate.Value)
            .First()
            .Value;
    }

    private static float? SelectLoad(IEnumerable<ISensor> sensors)
    {
        var candidates = sensors
            .Where(sensor => sensor.SensorType == SensorType.Load &&
                sensor.Value is float value && float.IsFinite(value) && value >= 0 && value <= 100)
            .Select(sensor => new { sensor.Name, Value = sensor.Value!.Value })
            .ToArray();

        if (candidates.Length == 0)
            return null;

        int Priority(string name)
        {
            if (name.Contains("GPU Core", StringComparison.OrdinalIgnoreCase)) return 10;
            if (name.Contains("Core", StringComparison.OrdinalIgnoreCase)) return 8;
            if (name.Contains("GPU", StringComparison.OrdinalIgnoreCase)) return 5;
            return 0;
        }

        return candidates
            .OrderByDescending(candidate => Priority(candidate.Name))
            .First()
            .Value;
    }

    private static string Format(float? value) =>
        value is float result
            ? result.ToString("R", CultureInfo.InvariantCulture)
            : "-";
}
