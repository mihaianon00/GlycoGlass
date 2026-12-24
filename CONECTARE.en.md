# Connect the phone to the laptop

[Citește în română](CONECTARE.md) · [Front page](README.en.md)

GlycoGlass can read glucose **straight from the app on your phone**, like a watch, even with no internet on the laptop. You need an **Android** phone with one of the apps below. This does not work with an iPhone: use Nightscout there.

> Not a medical device. Keep the alarms of your sensor and phone on. [Full warning](AVERTIZARE.md#english).

![The guide in the program](img/en-telefon.jpg)

**In short**

1. Turn on the server in the app on your phone.
2. Connect the laptop to the phone. **Bluetooth** is the most comfortable way, with no cable.
3. In GlycoGlass press **Connect**. The program takes you step by step and finds the phone by itself.

The **Connect** button is on the HUD, in the top bar, in the right-click menu and on the icon next to the clock. A yellow dot on it means no new values are coming in.

## 1. Turn on the server in the app

Pick your app. The button names are the ones in the app.

### Glucy (formerly JugglucoNG)

1. Open Glucy and press **Settings**, bottom right.
2. Scroll to **Sharing** and press **Web server**.
3. Turn on **Active**.
4. Turn off **Local only**. **Use SSL** stays off.

Optionally, write a key at **api_secret**. You then write the same key in GlycoGlass.

### xDrip+

1. Open xDrip+ → **Settings**.
2. Go to **Inter-app settings**.
3. Turn on **xDrip Web Service**.
4. Turn on **Open Web Service**.

Optionally, set a key at **Web service secret**.

**You use the Dexcom app and want xDrip+ to read from it, with no internet:** in xDrip+ → Settings → **Hardware Data Source** choose **Companion App**, then allow it to see notifications when Android asks. xDrip+ takes the value from the Dexcom app's notification. The sensor stays connected to Dexcom, as before.

### GlucoDataHandler

1. Open the three-dot menu → **Settings** → **Watch**.
2. Go to **Garmin and Fitbit watches**.
3. Turn on **Local web server**.
4. Below, under **Advanced**, turn on **Open web server**.

Optionally, set an **API Secret**.

**You use the Dexcom app and want it to read from there, with no internet:** in GlucoDataHandler → **Sources** turn on **Notification Reader (Beta)** and choose the Dexcom app. Allow it to see notifications.

### Juggluco

1. Open the left menu → **Settings**.
2. **Exchange data** → **Web server**.
3. Turn on **Active**.
4. Turn off **Local only** and **Use SSL**.

### Does the phone need internet?

- **No**, if the app reads the sensor directly or from the Dexcom app's notification.
- **Yes**, if your app takes glucose from Nightscout or another account on the internet. The laptop can be offline, the phone cannot.

## 2. Connect the laptop to the phone

### Bluetooth, no cable (recommended)

1. **On the phone, turn on “Bluetooth tethering”.** The easy way: open Settings and search for “tethering”. The path for each brand is [below](#where-tethering-is-on-your-phone).
2. **Still on the phone, open Settings → Bluetooth and leave that screen open.** Android shows itself to other devices only while this screen is open. If you close it, the laptop cannot see the phone, no matter how long it looks.
3. **In GlycoGlass: Connect → My phone → Bluetooth → Find the phone.** Choose your phone and compare the code on both screens. If it is the same, press “Yes” on the laptop and “Pair” on the phone.
4. **Join the laptop to the phone's network.** Press **Open in Windows**, open the row of your phone and, next to **Personal Area Network (PAN)**, press **Join**, then **Connect**. Microsoft's steps are [here](https://support.microsoft.com/en-us/Windows/Hardware/Bluetooth/connect-to-a-bluetooth-network-in-windows).

You pair only once. After you restart the laptop or the phone, you may have to press **Connect** again.

### Same Wi-Fi

At home, with the phone and the laptop on the same Wi-Fi, there is nothing else to do: go straight to step 3. Don't use this on a public Wi-Fi.

### Hotspot

Turn on the hotspot on the phone, then choose it from the Wi-Fi list on the laptop. Next time it connects by itself.

### USB cable, as a backup

1. Connect the phone with a cable that carries data, not only power.
2. On the phone, search Settings for “tethering” and turn on **USB tethering**. The switch works only while the cable is plugged in.
3. Wait a few seconds. A new network appears in Windows, like a wired one.

**Is there anything to install?**

- **Windows 11:** nothing. Windows already has what both kinds of phones need ([Microsoft's list](https://learn.microsoft.com/en-us/windows-hardware/drivers/usbcon/supported-usb-classes): RNDIS and NCM).
- **Windows 10:** usually nothing. Some newer phones use NCM, which Windows 10 does not have. If the network does not appear: Device Manager → right-click the device with the warning sign → Update driver → Browse my computer → Let me pick → Network adapters → Microsoft → **Remote NDIS Compatible Device** (a tip from the [Google Pixel forum](https://support.google.com/pixelphone/thread/376508958/usb-tethering-is-not-working-with-my-pc-in-device-manager-it-shows-that-cdc-ncm-driver-not-installe?hl=en)). Or switch to Bluetooth.
- **Samsung:** has [its own driver](https://developer.samsung.com/android-usb-driver), made for developers. Try it only if the phone does not appear, and get it only from Samsung's page.
- **You don't need “USB debugging”.** Leave it off.

### Where “tethering” is on your phone

This works on any Android: open Settings and type “tethering” in the search. Or swipe down from the top and hold the **Hotspot** tile ([Google help](https://support.google.com/android/answer/9059108?hl=en)).

| Phone | Path in Settings | How we know |
|---|---|---|
| Samsung | Connections → Mobile hotspot and tethering | tried on a Samsung Galaxy |
| Google Pixel | Network & internet → Hotspot & tethering | [Google help](https://support.google.com/pixelphone/answer/2812516) |
| Motorola | Network & internet → Hotspot & tethering | [Motorola help](https://help.motorola.com/hc/3378/60/global/en-us/jcb1208161452.html) |
| Xiaomi, Redmi, POCO | Portable hotspot → Bluetooth tethering; on newer ones, under Connection & sharing | [Xiaomi support](https://www.mi.com/global/support/faq/details/KA-492590/) |
| Honor | Mobile network → Personal hotspot → More | [Honor support](https://honor.com/my/support/content/en-us15834550) |
| OnePlus, OPPO, realme | Connection & sharing; on older OnePlus, Wi-Fi & network → Hotspot & tethering | [TechBone guide](https://www.techbone.net/oneplus/smartphone/bluetooth-tethering) |

Names change from one version and one language to another. **We could try only Samsung for real**; for the others the steps come from documentation. If your phone is different, tell us in Issues.

## 3. Let GlycoGlass find it

Press **Connect → My phone → Search**. If you set a key in the app, write it in its field. When the phone is found, the program shows the glucose value right away, so you can compare it with the phone.

The program first tries the known address, then the Bluetooth, cable and hotspot links, then the home network. If it cannot find the phone, write its address yourself.

You can have both Nightscout and the phone. The program takes the newer value, whichever way it comes.

## If it does not work

| What you see | What to do |
|---|---|
| “I see no phone” | Open Settings → Bluetooth on the phone and keep the screen lit. Press “Find the phone” again. |
| You see headphones, the sensor or the TV, but not the phone | Same thing: the Bluetooth screen on the phone must stay open. The sensor does not connect to the laptop and must be left alone. |
| Paired, but the phone isn't sharing its network | Turn on “Bluetooth tethering” on the phone and press “Find the phone” again. |
| “Join” does not appear in Windows | Close the Windows Settings window and open it again. If it still does not appear, turn tethering off and on. |
| “The app's server doesn't answer” | On the phone, in the app: server on, “Local only” off (Glucy, Juggluco) or “Open Web Service” / “Open web server” on (xDrip+, GlucoDataHandler). |
| It asks for a key | Write in GlycoGlass the same key as in the app. |
| Found, but the value is old | Look in the app on the phone. If it takes data from the internet, the phone must be online. |
| “Bluetooth tethering” is missing or won't start | Some carriers block it. Use your home Wi-Fi or the hotspot. |

## Good to know

- **Mobile data.** If the laptop has no other internet, it uses the phone's: Bluetooth, hotspot and cable can use up your mobile data.
- **Who can see your glucose.** While the server is on and open, anyone on the same network can read it. Set a key in the app and use only networks of your own.
- **Nothing goes to the internet** on this link: the laptop talks directly to the phone.
- **What was tried.** With Glucy, on a Samsung Galaxy, Wi-Fi, the USB cable and Bluetooth all worked. For xDrip+, Juggluco and GlucoDataHandler, the steps and the way they answer were checked in their public code, not on a phone.
- xDrip+, Glucy, Juggluco, GlucoDataHandler and Dexcom belong to their authors. GlycoGlass is not affiliated with them.
