// A temporary WPA2 access point of this PC (Wi-Fi Direct, legacy clients). The name and the key come as two lines
// over stdin. It ends with the program, and the program ends when stdin is closed.
using System;
using System.Collections.Generic;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Threading;
using Windows.Devices.Enumeration;
using Windows.Devices.WiFiDirect;
using Windows.Security.Credentials;

class Ap {
    static void Say(string s) { Console.WriteLine(DateTime.Now.ToString("HH:mm:ss.f ") + s); }
    static readonly List<WiFiDirectDevice> devices = new List<WiFiDirectDevice>();

    // The network takes the Wi-Fi adapter for itself, so it is only for a PC that has its internet on the cable.
    // ponytail: a VPN hides the Wi-Fi under it, look at the gateways when somebody has that
    static bool OnWifi() {
        try {
            using (var s = new Socket(AddressFamily.InterNetwork, SocketType.Dgram, ProtocolType.Udp)) {
                s.Connect("1.1.1.1", 53); // sends nothing: only asks Windows for the way
                var me = ((IPEndPoint)s.LocalEndPoint).Address;
                foreach (var n in NetworkInterface.GetAllNetworkInterfaces())
                    foreach (var a in n.GetIPProperties().UnicastAddresses)
                        if (a.Address.Equals(me)) return n.NetworkInterfaceType == NetworkInterfaceType.Wireless80211;
            }
        } catch (SocketException) {} // no internet: nothing to disturb
        return false;
    }

    static void Main(string[] args) {
        if (OnWifi()) { Say("the internet of this PC comes over Wi-Fi: no direct network"); return; }
        if (args.Length > 0) { Say("the Wi-Fi is free"); return; } // ap.exe check
        string ssid = Console.ReadLine(), key = Console.ReadLine();
        var listener = new WiFiDirectConnectionListener();
        listener.ConnectionRequested += (l, e) => {
            var info = e.GetConnectionRequest().DeviceInformation;
            Say("connection request");
            var op = WiFiDirectDevice.FromIdAsync(info.Id);
            op.Completed = (o, st) => {
                try {
                    var d = o.GetResults();
                    lock (devices) devices.Add(d);
                    foreach (var p in d.GetConnectionEndpointPairs()) Say("CLIENT " + p.RemoteHostName + " <- " + p.LocalHostName);
                    d.ConnectionStatusChanged += (x, y) => Say("client status " + x.ConnectionStatus);
                } catch (Exception ex) { Say("accept failed: " + ex.Message); }
            };
        };
        var pub = new WiFiDirectAdvertisementPublisher();
        pub.Advertisement.IsAutonomousGroupOwnerEnabled = true;
        pub.Advertisement.LegacySettings.IsEnabled = true;
        pub.Advertisement.LegacySettings.Ssid = ssid;
        pub.Advertisement.LegacySettings.Passphrase = new PasswordCredential { Password = key };
        pub.StatusChanged += (p, e) => Say("access point: " + e.Status + ", error " + e.Error);
        pub.Start();
        while (Console.ReadLine() != null) {}
        pub.Stop();
        Thread.Sleep(500);
        GC.KeepAlive(listener);
    }
}
