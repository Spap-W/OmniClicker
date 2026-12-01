# OmniClicker

**Windows 10/11**, **Linux X11** ve **Wayland** için hızlı, yerel bir otomatik tıklayıcı.

OmniClicker C++ ve Qt 6 ile yazılmıştır. Electron, tarayıcı motoru veya arka plan telemetrisi yoktur. Windows sürümü yerel `SendInput` API'sini; Linux sürümü ise oturumunuza göre X11/XTest, `/dev/uinput` veya evdev arka ucunu kullanır.

![OmniClicker ana penceresi](data/app_screenshot.png)

> English documentation: [README.md](README.md)

## Özellikler

- Windows için yerel `SendInput` arka ucu (ek sürücü gerekmez)
- Linux'ta X11, KDE Plasma, GNOME, Hyprland, Niri ve Sway desteği
- Sol, sağ ve orta fare tıklaması; ayrıca herhangi bir klavye tuşu
- Tek veya çift tıklama modu
- Milisaniyeden saate kadar ayarlanabilir tıklama aralığı
- İsteğe bağlı rastgele aralık (jitter)
- Fare tuşu veya klavye tuşu için basılı tutma süresi
- Tıklama limiti veya durdurulana kadar sınırsız çalışma
- 8 adede kadar bağımsız profil (sekme)
- Her profil için global kısayol; pencere odaktayken çalışan yedek kısayol
- Küçültülmüş başlatma / sistem tepsisinde çalışma
- Tıklamaları engellemeyen "autoclicker aktif" göstergesi
- Yüksek DPI uyumlu, tek örnekli uygulama
- Sade Qt 6 arayüzü; web teknolojisi yok

## İndirme ve çalıştırma

### Windows (önerilen)

1. [Releases](../../releases) sayfasını açın.
2. **`OmniClicker-Windows-x64.zip`** dosyasını indirin.
3. Zip'i herhangi bir klasöre çıkarın (örnek: `C:\Tools\OmniClicker`).
4. **`OmniClicker.exe`** dosyasını çalıştırın.

Normal kullanım için kurulum veya yönetici izni gerekmez. Zip'in içinde Qt ve gerekli çalışma zamanı DLL'leri hazırdır.

> **SmartScreen:** EXE imzalı olmadığı için Windows "Windows protected your PC" uyarısı gösterebilir. **More info → Run anyway** seçin. İsterseniz aşağıdaki adımlarla kendiniz de derleyebilirsiniz.

### Linux

[Releases](../../releases) sayfasından Linux arşivini indirebilir veya kaynaktan derleyebilirsiniz. Depo klasörünün içinden:

```bash
./scripts/build-linux.sh
cmake --install build
```

> `omniclicker` adlı dağıtım paketleri hâlâ eski, yalnızca Linux'u destekleyen
> upstream sürümü işaret edebilir. Windows arka ucu ve son düzeltmeler için bu
> depodan derleyin.

## Kullanım

1. Tıklama aralığını ve birimini seçin.
2. Fare tuşunu (veya **Custom key**) ve tek/çift tıklama türünü seçin.
3. İsteğe bağlı olarak **Hold**, **Limit** veya **Randomize** ayarlarını açın.
4. Bir **Hotkey** belirleyip **Apply** düğmesine basın.
5. **Start clicking** düğmesine basın veya başka bir uygulamadayken global kısayolu kullanın.
6. Durdurmak için aynı kısayola tekrar basın.

Her sekme kendi ayarlarına ve kısayoluna sahip bağımsız bir profildir. **+** düğmesiyle yeni profil ekleyin (en fazla 8), sekme kapatma düğmesiyle silin.

Tüm profillere uygulanan ayarlar:

- **Start minimized**
- **Keep running in background with tray icon**
- **Show overlay when clicking**

### Komut satırı

```text
OmniClicker.exe --start-minimized    # Windows
omniclicker --start-minimized        # Linux

OmniClicker.exe --toggle             # Windows
omniclicker --toggle                 # Linux
```

Uygulama zaten açıksa ikinci çalıştırma komutu mevcut örneğe gönderir.

## Windows notları ve sınırlamalar

- **Yönetici olarak çalışan uygulamalar:** Windows, normal bir sürecin yönetici yetkili bir uygulamaya sentetik girdi göndermesini engeller. Yönetici uygulamaya tıklamak için OmniClicker'ı da yönetici olarak çalıştırın.
- **Oyunlar ve anti-cheat:** birçok anti-cheat sistemi `SendInput` girdisini engeller. OmniClicker normal masaüstü otomasyonu ve erişilebilirlik içindir; anti-cheat atlatmak veya oyun kurallarını aşmak için tasarlanmamıştır.
- **Tam ekran (exclusive fullscreen):** gösterge tam ekran oyunların üzerinde görünmeyebilir. Gösterge istiyorsanız kenarlıksız/pencere tam ekran kullanın.
- **Global kısayollar:** yönetici yetkili bir pencere odaktayken Windows, OmniClicker da yönetici değilse `RegisterHotKey` kısayolunu iletmez. Kısayol başka bir uygulama tarafından kullanılıyorsa farklı bir tuş seçin.
- **Özel tuşlar:** tuşlar fiziksel tuş olarak gönderilir. Üretilen karakter etkin klavye düzenine bağlıdır.
- **SmartScreen:** yapı imzalı olmadığı için uyarı normaldir. İsterseniz kaynaktan derleyin.

## Kaynaktan derleme

### Windows

Gereksinimler:

- Windows 10/11 (64-bit)
- Visual Studio 2022 ve **Desktop development with C++** (veya MinGW-w64 64-bit)
- CMake 3.20+
- Ninja
- Qt 6.4+ (MSVC 2022 64-bit veya uyumlu MinGW kiti)

**Developer PowerShell for VS 2022** açıp çalıştırın:

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:\Qt\6.8.3\msvc2022_64"

cmake --build build
cmake --build build --target deploy
```

`deploy` hedefi `windeployqt` ile `build\dist` altında taşınabilir klasör oluşturur.

Tek komutla derleme ve zip paketleme:

```powershell
.\scripts\build-windows.ps1 -QtDir "C:\Qt\6.8.3\msvc2022_64"
```

Çıktılar:

```text
build\dist\OmniClicker.exe
build\OmniClicker-Windows-x64.zip
```

### Linux

Gereksinimler:

- CMake, C++17 derleyici, Qt 6.4+
- X11 ve libXtst
- İsteğe bağlı: LayerShellQt + wayland-client (yerel Wayland göstergesi)
- İsteğe bağlı: KGlobalAccel (KDE yerel kısayol arka ucu)

**Debian / Ubuntu**

```bash
sudo apt install cmake build-essential qt6-base-dev libx11-dev libxtst-dev libxext-dev
```

**Arch**

```bash
sudo pacman -S cmake gcc qt6-base libx11 libxtst layer-shell-qt
```

**Fedora**

```bash
sudo dnf install cmake gcc-c++ qt6-qtbase-devel libX11-devel libXtst-devel layer-shell-qt
```

**openSUSE**

```bash
sudo zypper install cmake gcc-c++ libqt6-qtbase-devel libX11-devel libXtst-devel layer-shell-qt
```

Derleme ve kurulum:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build -j"$(nproc)"
cmake --install build
```

Veya:

```bash
./scripts/build-linux.sh
```

Sistem geneline (`/usr` önekiyle) kurulumdan sonra `uinput` modülünü yükleyip udev'i yeniden başlatın:

```bash
sudo modprobe uinput
sudo udevadm control --reload-rules
sudo udevadm trigger --name-match=uinput
```

`~/.local` altına kurduysanız paketteki `lib/udev/rules.d/40-omniclicker-uinput.rules` dosyasını `/etc/udev/rules.d/` altına, `lib/modules-load.d/omniclicker-uinput.conf` dosyasını `/etc/modules-load.d/` altına kopyalayıp udev'i yeniden başlatın. `uaccess` kuralının etkinleşmesi için yeniden oturum açmanız gerekebilir.

### Testler

```bash
ctest --test-dir build --output-on-failure
```

## Yapılandırma

Profiller ve ayarlar tek bir INI dosyasında tutulur:

| Platform | Yol |
| --- | --- |
| Windows | `%LOCALAPPDATA%\omniclicker\Omni Clicker\config.ini` |
| Linux | `~/.config/omniclicker/Omni Clicker/config.ini` |

OmniClicker kapalıyken dosyayı silmek tüm ayarları sıfırlar.

## Sorun giderme

**Hiç tıklama olmuyor**
- Hedef uygulama yönetici olarak çalışıyorsa OmniClicker'ı da yönetici çalıştırın.
- Bazı oyunlar sentetik girdiyi yok sayar. Kenarlıksız/pencere modunu deneyin.
- Linux Wayland'da Status panelindeki arka ucu kontrol edin. `/dev/uinput` için verilen udev kuralı ve yeniden oturum açma gerekebilir.

**Global kısayol çalışmıyor**
- Başka bir program tuşu kullanıyor olabilir. `F6` veya `Ctrl + F8` deneyin.
- Windows'ta iki uygulama da aynı yetki seviyesinde olmalıdır.
- OmniClicker penceresi odaktayken yedek kısayol yine çalışır.

**Gösterge görünmüyor**
- Windows'ta exclusive fullscreen oyunlar göstergenin üzerini kapatabilir. Kenarlıksız tam ekran kullanın.
- Wayland'da gösterge için Qt 6.8+ ve `zwlr_layer_shell_v1` destekleyen bir compositor gerekir.

**Windows'ta uygulama açılmıyor**
- Zip'in tamamını çıkarın; EXE'yi zip görüntüleyicisinin içinden çalıştırmayın.
- `windeployqt` Visual C++ Redistributable'ı kopyalamadıysa Microsoft Visual C++ Redistributable kurun veya release zip'ini kullanın.

## Proje yapısı

```text
src/                    Uygulama kaynakları
  backends/             Girdi arka uçları (Windows SendInput, X11, uinput, evdev)
  hotkeys/              Global kısayol arka uçları
  overlay/              Wayland layer-shell göstergesi
data/                   Simgeler, masaüstü girdisi, AppStream meta verisi
resources/              Windows simgesi, manifest, sürüm kaynağı
tests/                  Qt testleri
scripts/                Windows ve Linux derleme yardımcıları
.github/workflows/      CI: Windows + Linux derleme ve release
```

## Katkı ve lisans

OmniClicker, **limonyx** tarafından geliştirilen orijinal [omniclicker](https://github.com/limonyx/omniclicker) projesine dayanır. Bu depo; yerel Windows arka ucunu, taşınabilir Windows paketlemesini ve platformlar arası derleme/CI desteğini ekler; orijinal Linux arka uçlarını korur.

**GNU General Public License v3.0 veya sonrası** lisansı altındadır. Ayrıntılar için [LICENSE](LICENSE) dosyasına bakın.

Projeyi faydalı bulursanız orijinal geliştiriciyi destekleyebilirsiniz: <https://ko-fi.com/limonyx>.
