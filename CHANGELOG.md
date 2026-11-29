# AIHorizon 1.4.0

- **Touch-friendly interface.** The horizon, diagnostics, and release notes use a Qt Quick interface that adapts to portrait and landscape screens.
- **Windows manual mode.** Use the arrow keys to adjust pitch and bank. On Android, the horizon follows the device’s sensors.

- **Smoother horizon.** The display follows incoming sensor readings and uses fractional bank angles for small movements.
- **Bank past 90°.** The horizon uses the screen’s axes in portrait and landscape. If the device is nearly flat, the app tells you when gravity gives too little information to show bank reliably.
- **Gravity sensor support.** AIHorizon uses gravity-only readings when the sensor backend supports them and falls back to the accelerometer when needed.
- **Optional sensor diagnostics.** Open **Sensor diagnostics** from the top-right menu to see available readings and heading.

Reopen these notes from **What’s New** in the top-right menu.
