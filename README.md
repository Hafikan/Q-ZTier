# Q-ZTier — ZeroTier GUI Client for Linux

**Q-ZTier** is a lightweight, native desktop GUI for managing [ZeroTier](https://www.zerotier.com/) networks on Linux. Built with **Qt 6** and **C++17**, it provides a clean dark-themed interface to join, leave, and monitor ZeroTier virtual networks without touching the command line.

## Features

- **Network Management** — Join, leave, and inspect ZeroTier networks with a single click
- **Peer Monitoring** — View connected peers, latency, roles, and network paths in real time
- **Service Control** — Start and stop the `zerotier-one` systemd service directly from the GUI
- **Node Status** — See your ZeroTier node ID, version, and online/offline status at a glance
- **Dark Theme** — Ships with a built-in dark stylesheet (KvantumDark palette)
- **Auto Refresh** — Networks and service status update automatically on a timer
- **Waybar Widget** — Bonus shell script to display ZeroTier status in Waybar

## Screenshots

<!-- Add screenshots here -->
<!-- ![Q-ZTier Main Window](screenshots/main.png) -->

## Requirements

- **Qt 6** (Widgets + Network modules)
- **CMake** 3.16+
- **ZeroTier One** service installed (`zerotier-one`)
- Linux with **systemd** (for service control)
- Read access to `/var/lib/zerotier-one/authtoken.secret`

## Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

## Run

ZeroTier stores its auth token at `/var/lib/zerotier-one/authtoken.secret`, which is only readable by root. You can either:

1. **Run as root** (not recommended):
   ```bash
   sudo ./build/Q-ZTier
   ```

2. **Grant your user read access** (recommended):
   ```bash
   sudo usermod -aG zerotier-one $USER
   # or
   sudo chmod 644 /var/lib/zerotier-one/authtoken.secret
   ```

Then simply launch:
```bash
./build/Q-ZTier
```

## Waybar Integration

A Waybar widget script is included in `extra/zt-waybar.sh`. Add it to your Waybar config:

```json
"custom/zerotier": {
    "exec": "/path/to/zt-waybar.sh",
    "return-type": "json",
    "interval": 10
}
```

It displays your ZeroTier IP addresses and network status in the bar tooltip.

## Project Structure

```
Q-ZTier/
├── main.cpp              # Application entry point
├── mainwindow.*          # Main window with sidebar navigation
├── zerotierapi.*         # ZeroTier local API client (localhost:9993)
├── joinnetwork.*         # Join network dialog
├── networkinfo.*         # Network details dialog
├── networkscan.*         # Network scan dialog
├── peerswindow.*         # Peers view
├── aboutdialog.*         # About dialog
├── darktheme.qss         # Dark theme stylesheet
├── extra/zt-waybar.sh    # Waybar status widget
└── CMakeLists.txt        # Build configuration
```

## How It Works

Q-ZTier communicates with the ZeroTier One service through its local REST API at `http://localhost:9993`. It reads the authentication token from `/var/lib/zerotier-one/authtoken.secret` and uses Qt's `QNetworkAccessManager` to make API calls for network management, peer discovery, and status monitoring.

## Contributing

Contributions are welcome! Feel free to open issues and pull requests.

## License

This project is open source. See the [LICENSE](LICENSE) file for details.
