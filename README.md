# SegmentCrew Tessera

<h1 align="center"><img src="store.png" width="100%" alt="SegmentCrew"></h1>

A clock screensaver for Tessera where tiny pixel workers rebuild the seven-segment digits every minute.

## Installation

1. Extract the ZIP archive and copy the `segment_crew` folder into `tessera-plugins/` in your Home Assistant configuration directory.

   The resulting path should be:

   `homeassistant/tessera-plugins/segment_crew/tessera-plugin.yaml`

   If the `tessera-plugins` directory does not exist in your Home Assistant configuration folder, create it first.

2. Open Tessera on your display and navigate to **Plugins → Add with a link → Test a folder**.
3. Enter `segment_crew`, add the plugin and install it.

## Setup

Under **Screensaver**, choose **Add from plugins**, select **SegmentCrew** and move it above **Clock**.

A tap wakes the screen.

## Compatibility

Built for the **Guition ESP32-S3-4848S040 (480 × 480)** running Tessera.

## Credits & License

SegmentCrew Tessera is a port of the original [SegmentCrew](https://github.com/pcupit/SegmentCrew) project, adapted as a plugin for Tessera.

The original project was created by the SegmentCrew contributors and is licensed under the [MIT License](https://github.com/pcupit/SegmentCrew/blob/main/LICENSE).

Copyright (c) 2026 SegmentCrew contributors

This plugin port adapts the original implementation for the Tessera screensaver system. Original copyright notices and license terms are retained where applicable.
