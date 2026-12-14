## Release Note

### 2020/12/18

1. Initialize codebase.
2. Set default baudrate to 921600

### 2020/12/25

1. Add Firmware download demo

2. Support sending PAIR through TCP socket

### 2021/02/01

1. Add PANL Command

2. Add configuration file

### 2021/03/22

1. Update ANLD porting tutorial
2. Add auto_download_epo config xml

### 2021/03/29

1. Add PowerGPS support
2. Fix Glonass satellite USED_IN_FIX bug.

### 2021/06/03

1. Backup firmware when download finish

2. Pack 3335 bin to vendor.img

### 2021/08/19

1. Add SPI Support
2. Add configuration

### 2021/11/25

1. Add auto update EPO.

### 2023/01/17

1. Modify image.

### 2023/06/04

1. Add notice for powergps_port and debug_port

### 2024/07/06

1. Resolved an issue where the ELPO would be downloaded multiple times due to a bug.
2. Avoid download ELPO/EPO too much in 12 hours.
3. Reduce log.

### 2024/07/15

1. Support Low baudrate.
2. Check printable ASCII characters in NMEA.

### 2024/09/05 V7.3.0

#### New Feature

1. Support AIDL for Android 13/14/15 
2. Support host assistant.
3. Support NTP client
4. Support wakelock.
5. Add more configuration in anld_user_setting.xml

### 2024/10/29 V7.6.0

#### Bug Fix

1. Fix incorrect argument in deinitialization.

### 2025/03/21 V7.7.0

#### New Feature

1. Backward compatible with HIDL version 2.1.
2. Added ExtGnss interface demo for customer data.
3. Added barometer sensor driver.

#### Change Feature

1. Adjusted ELPO download strategy.

#### Bug Fix

1. Fix a bug which will cause ANLD crash when send delete_aiding_data too fast.

### V7.7.1

#### Bug Fix

1. Fixed a rare bug that prevented ELPO from being downloaded.

2. Fixed a bug that caused ELPO to be unusable after an ANLD reboot.

### V7.7.2

#### New Feature

1. Backward compatible with HIDL version 2.0.

### V7.7.3

#### Change Feature

1. Remove unsupported elpo files.

### V7.7.4

#### New Feature

1. Support AG3365 SPI communication.

### V7.7.5

#### Bug Fix

1. Fix a bug that prevents the firmware update from being triggered.
2. Fixed a bug in the location-saving mechanism that prevented the latest location from being saved.

### V7.8.0

##### New Feature

1. Add support for SPI interface.

#### Change Feature

1. Verify peer CERT when downloading ELPO.

##### Bug Fix

1. Fix a bug that prevents the GPS from being switched to non-periodical mode while in the IDLE state.
2. Fix a bug that may lead to message drops when ANLD transfers too much data to AIDL/HIDL at once.
3. Fix coverity issue.

### V7.9.0


#### Change Feature

1. Improved AG3335 firmware download speed over SPI.
2. Added support for RTCM packet decoding.
3. Improved the reliability of log saving.

##### Bug Fix

1. Fixed an issue where log saving incorrectly triggered thread termination.
2. Fixed the reporting logic for satellite usage flags.

