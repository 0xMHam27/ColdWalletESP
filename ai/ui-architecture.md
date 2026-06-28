# UI Architecture

Framework:
LVGL v9

Resolution:
800x480

Platform:
Desktop Simulator
ESP32-S3

Structure:

ui/
├── screens/
├── components/
├── theme/
├── assets/
└── navigation/

Rules:

- Reusable component only
- No business logic in screen files
- No crypto logic in UI layer
- No storage logic in UI layer
- Navigation isolated
