## Android + AG3335 Porting Guide (Date: 20250325)

[TOC]

<div STYLE="page-break-after: always;"></div>

### Architecture

![architecture](doc/architecture.png)

<div STYLE="page-break-after: always;"></div>

### Release Folder Structure

```
Y:.
├─vendor
│  └─airoha
│      ├─daemon
│      │  └─anld
│      ├─common
│      └─hardware
│          └─interfaces
│              └─gnss
└─device
    └─airoha
        └─common
            └─sepolicy
```

<div STYLE="page-break-after: always;"></div>

### Pins of GPS Chip

| Pin Name                         | Usage                                | ANLD Ready |
| -------------------------------- | ------------------------------------ | ---------- |
| Chip Enable/Reset_B              | Power on/off GPS Chip                | √          |
| Host Wakeup GPS Pin <sup>1</sup> | Host use this pin to wakeup GPS Chip | √          |
| GPS Wakeup Host Pin <sup>2</sup> | 3335 use this pin to wakeup host     | √          |

<sup>1</sup> This pin is not necessary when use SPI, because slave SPI driver has ability to wakeup CM4.

<sup>2</sup> For testing, we assume that the android board will **NOT** enter sleep mode.
**If use SPI for data communication, this pin should be use to listen for an interrupt from slave**

#### Behavior of GPS Wakeup Host Pin

Every time the GPS wakes up the AP, ANLD will keep the GPS powered on for 2 minutes.

![gps_wakeup_host_flow](doc/GPS_WAKEUP_HOST.png)

### Porting Tutorial

#### Merge code to aosp

##### Put folders under "vendor" into ${ANDROID_SDK}/vendor

This folder contains the core implementation of the Android GNSS driver.

##### Add "device/airoha/common/sepolicy" in Android Sepolicy Path.

Those *.te and _contexts files define a series of permissions for each normal file, device node, etc. Therefore, developers need to label the platform-specific items with the correct names.

For example, in `file_contexts`, we label `/dev/ttyUSB0` as `airoha_mock_gps`, because we use this device node to communicate with GPS chip.

```
/dev/ttyUSB0         u:object_r:airoha_mock_gps:s0
/dev/spidev1.0       u:object_r:airoha_gps_spi:s0  
```

TThe serial name varies from platform to platform (such as `/dev/ttyS1`). So remember to **replace**`/dev/ttyUSB0` with the platform-defined serial name.

##### Add the following code in Product Makefiles

**For Android 14+, change to <u>android.hardware.gnss-service.airoha</u>**

For platforms that use HIDL, the names can be found as follows.

| HAL Name | Daemon Name                                |
| -------- | ------------------------------------------ |
| HIDL1.0  | `android.hardware.gnss@1.0-service-airoha` |
| HIDL1.1  | `android.hardware.gnss@1.1-service-airoha` |
| HIDL2.0  | `android.hardware.gnss@2.0-service-airoha` |
| HIDL2.1  | `android.hardware.gnss@2.1-service-airoha` |

```
PRODUCT_PACKAGES += \
    libcurl \
    android.hardware.gnss@2.0-service-airoha \ <== daemon name
    airoha.hardware.anld
```

For Android HIDL 1.0, we use Android.mk as build script. So .xml file need to be included separately.

```makefile
# Add in product .mk file
GNSS_1_0_PATH = vendor/airoha/hardware/interfaces/gnss/1.0/default/
DEVICE_MANIFEST_FILE += $(GNSS_1_0_PATH)/android.hardware.gnss@1.0-service-airoha.xml
```

##### Config TTY Name(Only For UART) in both xml files.

```
// anld_user_setting.xml
    <uart>
      <name>/dev/ttyUSB0</name>
      <!-- Uart Flow Control: none/software/hardware -->
      <flow_control>software</flow_control>
    </uart>

// anld_user_setting_factory.xml
    <uart>
      <name>/dev/ttyUSB0</name>
      <!-- Uart Flow Control: none/software/hardware -->
      <flow_control>software</flow_control>
    </uart>
```

> If you want to communicate with AG3335 through SPI or I2C, you need to implement a port driver.

##### Implement your own GPIO-Control Function in the following wrapper

Unlike UART, the ways to initial GPIO are different in different platform. It's better for developers to implement GPIO control function base on their specific platform.

<u>${SDK_PATH}\vendor\airoha\daemon\anld\driver\gpio\GPIOControl.cpp</u>

```C
void portPowerOnChip();              // Must Be Implemented
void portPowerOffChip();          // Must Be Implemented
void portGenerateInterrupt();    
void portGnerateInterruptLow();   // Must Be Implemented
void portGenerateInterruptHigh(); // Must Be Implemented
```

PortGnerateInterruptLow() and portGenerateInterruptHigh() control the same gpio(**HOST_WAKEUP_GPS_PIN**), but output different value.

The **HOST** platform is different, so You need to modify the original flow and implement GPIO control according to your platform .

And there is also a simple driver provided in `kernel/driver/airoha/`. After merged, it will show a special device node named “/dev/airoha_gps” which allow code in user space to access it.

> There might be a confusion about the pin named chip_ldo_gpio because you cannot find it in our reference design. Actually, this pin is just used to control the power of our EVK. In the customer's design, the code controlling this pin will be replace with the code that actually control the power of GPS chip.

### Debug Tutorial

#### Use PowerGPS

ANLD supports viewing nmea and satellite in PowerGPS

PowerGPS defaultly will connecting 127.0.0.1:127.0.0.1, acting as **client**.

![image-20210329135705843](doc/powergps_setting.png)

So developers need to forware the Windows TCP to Android TCP.

adb forward tcp:7005 tcp:21121  ==> forward windows tcp port 7005 to android tcp port 21121

**21121** is the tcp port configured in anld_user_setting.xml

Click “Connect” and open gps app in android, NMEA sentences will be redirect to PowerGPS.

#### Capture ANLD Log

Developers can use <u>adb logcat</u> to capture anld log.

Currently the Log Level is set to Debug.

#### Check nmea output

1. Register Nmea listener at app layer, and you can get the nmea.

2. Use 3-party APK.

#### Get Location

ANLD will update location to framework through HIDL, and user could use APP to get location.

### Factory Test Command

#### Preparation

There is a socket bind at **0.0.0.0:3335** which permit user to send PAIR command to 3335 and get response. The following steps can help connect to anld through a PC or smartphone.

1. Connect to ANLD.
   
   a. Make sure that both  your smartphone/PC and Android board have connected to the same Wi-Fi.
   
   b. Or Connect 127.0.0.:3335 if your program is onboard.

2. Use `ifconfig​` to get the ip address of Android Board, such as 192.168.0.3

3. Install a TCP software in smartphone/PC and connect 192.168.0.3:3335

4. send `PANL001` , and check whether you get the version information as response.

**It should be noted that exposing a port at 0.0.0.0 is not safe, so please NEVER enable it in config file unless in factory test.**

#### Send PAIR Command

##### Data Format

For PAIR command, please reference to Airoha_IoT_SDK_for_{CHIP}_API_Reference_Manual.html

![pair_format](./doc/pair_format.png)

User does not need send Preamble and Checksum. However,  a **Function Response Field** must be appended to the origin DataField.

| Tracker ID | PktType | Datafiled | Func Response |
| ---------- | ------- | --------- | ------------- |
| PAIR       |         |           | 0，1，2         |

Func Response：

0：No need response

1：add response listener

2：remove response listener

There is a CW Test example as below.

![cw_test](doc/cw_test.png)

#### Send PANL Command

PANL Command is another type of debug command, which let user can directly do gnss start or gnss stop without Android framework.

| Command | Usage        | Response                      |
| ------- | ------------ | ----------------------------- |
| PANL001 | Test Command | ANLD Version                  |
| PANL002 | Open Gnss    | Command OK, and GPS DSP Start |
| PANL003 | Close Gnss   | Command OK, and GSP DSP Stop  |

### ANLD GPS Operation Flow

![](doc/GPS_OP.png)

### Transportation Layer Compatibility

The table below shows the transportation methods supported by ANLD.

|        | UART | SPI | I2C |
| ------ | ---- | --- | --- |
| AG3335 | √    |     |     |
| AG3352 | √    |     |     |
| AG3365 | √    | √   |     |

### Host Download Firmware Demo

Defaultly, ANLD will trigger download process when boot, except that the previous download process is successful.

For the bin files needed by the download manager, please refer to [Build GPS Firmware](#build-gps-firmware-to-image).

### ELPO Aiding

To shorten the TTFF, ANLD automatically provides ELPO and UTC aiding data to the GPS chip when it receives an aiding request from the chip.

#### How EPO Files Are Updated

1. **ANLD** triggers a download request for three-day ELPO files one minute after boot.
   1. If the download succeeds, the ELPO files are updated after one day.
   2. If the download fails, the ELPO files are updated after 20 minutes.
2. Whenever the GPS starts, ANLD triggers a download request for ELPO files if the existing files are invalid.

#### Configure ELPO Download Parameters

Configure the **vendorID**, **ProjectID**, and **DeviceID** in the XML file.

#### Configure the ELPO URL

> **Important:** Before creating a final release, developers must set their own ELPO URL in `platform_event.h`.

For example, update `PLATFORM_EPO_URL_PATTERN` with the project-specific ELPO server address. Keep the four `%s` placeholders unchanged because ANLD uses them for the file name, vendor ID, project ID, and device ID.

```cpp
#define PLATFORM_EPO_URL_PATTERN \
    "https://elpo.example.com/%s?vendor=%s&project=%s&device_id=%s"
```

### Configuration

Developers can config some item in anld_user_setting.xml instead of modify the source code.

xml path: ${SDK_PATH}\vendor\airoha\daemon\anld\anld_user_setting.xml

Android AOSP: ${ROOT}\vendor\etc\airoha_config\anld_user_setting.xml

The available configuration items are as follow.

| Item Name                    | Description                                                                                                                                                                                                                                                         |
| ---------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| output_debug_log             | Default True. <br> If True, 3335 debug log will be output at communication port. when **uart_log_record** is true, those logs will be stored at disk, by which we can analyse performance issue.                                                                    |
| output_binary_log            | Default True. <br> This must be set to true, or ANLD can't parser some necessary data.                                                                                                                                                                              |
| epo_vendor_id                | Set valid vendor id to enable EPO                                                                                                                                                                                                                                   |
| epo_project_name             | Set valid project id to enable EPO                                                                                                                                                                                                                                  |
| epo_device_id                | Set valid device id to enable EPO.                                                                                                                                                                                     |
| epo_file_path                | Set valid file path to enable EPO                                                                                                                                                                                                                                   |
| debug_port                   | Default 3335. <br> If this value is larger than 0 , ANLD will listen at 0.0.0.0:xxxx which will accept connection of a tcp client. Factory Command can be send to this port.<br />Set to -1 to disable this port<br/>**Only enable it when debug or factory test.** |
| powergps_port                | Default 21121<br />If this value is larger than 0 , ANLD will listen at 0.0.0.0:xxxx which will accept connection of a tcp client. PowerGPS socket use this port<br />Set to -1 to disable this port<br/>**Only enable it when debug or factory test.**             |
| raw_measurement_support      | Default True. <br> If True, ANLD will parser raw measurement. <br >**This Must be set to TRUE, or CTS will failed.**                                                                                                                                                |
| uart_log_record              | Default True. <br> If True, the uart log will be store at /data/vendor/airoha                                                                                                                                                                                       |
| auto_lock_sleep              | Default False.   <br> If True, ANLD will **NOT** send "unlock sleep" to 3335, which let 3335 not enter tickness mode when it is idle.                                                                                                                               |
| auto_download_epo            | Default False.<br />if True, ANLD will Enable auto download epo flow                                                                                                                                                                                                 |
| wake_duration                | Default 1000.<br />How long will anld keep **wakeup** status after data in or data out.                                                                                                                                                                             |
| need_wakeup_before_send_data | Default True <br />If use SPI for data transfer, please set this to False.                                                                                                                                                                                          |

#### Config xml without build

Developers can change setting without building android and flashing again.

1. open terminal

2. ```bash
   adb pull vendor/etc/airoha_config/anld_user_setting.xml .
   ```

3. modify config

4. ```bash
   adb root
   adb remount
   adb push ./anld_user_setting.xml vendor/etc/airoha_config/
   ```

### Communication Driver

#### Select Driver

配置文件目录：${source}\vendor\airoha\daemon\anld\platform\inc\anld_customer_config.h

```C
#define COMMUNICATION_INTERFACE_UART   0
#define COMMUNICATION_INTERFACE_SPI    1
#define COMMUNICATION_INTERFACE_SELECT COMMUNICATION_INTERFACE_UART <==
```

#### SPI Driver

##### SPI Read

<img title="" src="doc/spi_read.png" alt="spi read" width="293">

##### SPI Write

<img title="" src="doc/spi_write.png" alt="spi read" width="321">

### Build GPS Firmware to Image

GPS Firmware binaries are placed in vendor\airoha\daemon\anld\gnss_demo.

**Due to changes in the download flow, Android now only supports UART download.**

The "gnss_demo" folder need to be created manually.

Then, we use Android.bp to tell the build system to include the specific binary.

Here is an example.

```
prebuilt_etc {
    name: "gnss_demo.bin",
    src: "gnss_demo/gnss_demo.bin",
    sub_dir: "gnss",
    vendor:true,
}
```

Please add a node for the `flash_download.cfg` file and also add nodes for all the files listed within it.

Beside, a **DA binary** is also need for downloading firmware.

Finally, include all the names of `prebuilt_etc` in the "requires" node of `airoha.hardware.anld`.

```
    required:[
        "anld_user_setting.xml",
        "gnss_config.bin",
        "gnss_demo.bin",
        "partition_table.bin",
        "ag3335_da.bin",
        "bootloader.bin",
        "flash_download.cfg",
    ],
```

#### File List

| Filename            | AG3335 | AG3352 | AG3365 |
| ------------------- | ------ | ------ | ------ |
| flash_download.cfg  | √      | √      | √      |
| partition_table.bin | √      | √      | √      |
| bootloader.bin      | √      | √      | √      |
| gnss_demo.bin       | √      | √      | √      |
| gnss_config.bin     | √      | √      | √      |
| ag3335_da.bin       | √      |        |        |
| ag3352_da.bin       |        | √      |        |
| ag3365_da.bin       |        |        | √      |

> ag3335_da.bin is used after GNSS SDK V3.2.2, and it's located at SDK_ROOT/project/ag3335_evk/host_example/host_download_demo_by_airoha_da
> 
> To avoid the issue of a path being too long, it is recommended to shorten the folder's name.
> 
> Extra AG3335_hdl_demo_airoha_da_UART115200_3_20240227.rar and find ag3335_da.bin

> ag3352_da.bin is used after GNSS SDK V3.2.2, and it's located at SDK_ROOT/project/ag3352_evk/host_example/host_download_demo_by_airoha_da
> 
> To avoid the issue of a path being too long, it is recommended to shorten the folder's name.
> 
> Extra AG3352_hdl_demo_airoha_da_UART115200_3_20240311.rar and find ag3352_da.bin

> ag3365_da.bin is used after GNSS SDK V3.2.2, and it's located at SDK_ROOT/project/ag3365_evk/host_example/host_download_demo
> 
> To avoid the issue of a path being too long, it is recommended to shorten the folder's name.
> 
> Find ag3365.bin in AG3365_hdl_demo_airoha_da_20240726\AG3365_hdl_demo_airoha_da_UART115200_3

> For version before GNSS SDK V3.2.2, please contact AIROHA.

### Low Baudrate Support

If some machines only support low baud rates, such as 115200bps, we provide corresponding support. Here are the steps to follow:

1. First, please disable support_raw_measurement and output_debug_log in the XML files.

2. Remove gnss_app_send_command("002") from the gnss_app_task_main function in gnss_app.c.

3. Then, you can change the baud rate of the GPS firmware in the configuration tool.

4. Finally, update the baudrate in default_platform.cpp.

```
    mUartComm =
        new UartVirtualDriver(this, AG3335_UART_DEV, 921600, uartFlowControl);
```

> Please not use the macro named "LOW_BAUD" because it has been **deprecated**.

### Airoha ExtGnss Interface

> This interface is not included in official release, please contact AIROHA if this interface is needed.

With the Airoha ExtGnss interface, upper-level users can send customized data to the GPS chip.

To use this interface, firstly, declare it in compatible_matrix.xml

```xml
<!-- hardware\interfaces\compatibility_matrices -->
    <hal format="hidl">
        <name>vendor.airoha.hardware.extgnss</name>
        <version>1.0</version>
        <interface>
            <name>IExtGnss</name>
            <instance>default</instance>
        </interface>
    </hal>
```

Secondly, export `HAS_AIROHA_EXTGNSS` before build Android.

```bash
export HAS_AIROHA_EXTGNSS=1.0
```

If it's inconvenient to set the environment variable, we suggest modifying this variable in `SDK_ROOT\vendor\airoha\daemon\anld\property_parser.go`.

```go-module
var AirohaExtGnssInterface = "1.0"
```

Support version list:

| Version  | Hash  |
| -------- | ----- |
| hidl_1_0 | Unset |

### Notice

Due to privacy policy, we will release anld_service in **libanldservice.a** , which is compiled for arm64/arm platform, if your project use other platform, please let us know and we will release libs base on specific platform.

### FAQ

#### can't find import: "android/soong/etc"

This issue arises because the older build system did not include the Soong package. Please navigate to `vendor\airoha\daemon\anld\property_parser.go`.

```
// Remove "android/soong/etc"
import (
    "android/soong/android"
    "android/soong/cc"
    "android/soong/etc" <== Remove this line
    "fmt"
    "time"
)
```

```
func xmlIncludeControl() android.Module {
    // module := etc.PrebuiltEtcFactory()
    module := android.PrebuiltEtcFactory() <== Use android.* function to build module.
    // module.properties.Src
    android.AddLoadHook(module, xmlIncludeControlProc)
    return module
}
```
