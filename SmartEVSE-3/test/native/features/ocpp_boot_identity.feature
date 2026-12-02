Feature: OCPP BootNotification Charge Point Identity
  The owner can override the charge point identity that SmartEVSE reports in
  the OCPP 1.6 BootNotification, so a backend's allow-list and firmware-matching
  rules can be exercised during testing. Six fields are configurable from the
  OCPP section of the web UI: chargePointVendor, chargePointModel,
  chargePointSerialNumber, firmwareVersion, meterType and meterSerialNumber.

  Each field starts out following its built-in default ("Stegen Electronics",
  "SmartEVSE", the controller serial number, the running firmware version, the
  configured EV meter's name, and no meter serial).
  Saving a value that differs from the default stores an override; saving the
  default again returns the field to following the default, so firmwareVersion
  keeps tracking upgrades unless the owner deliberately pinned it.

  chargePointVendor and chargePointModel are required by OCPP 1.6 and can never
  be sent empty. The four optional fields are omitted from the BootNotification
  JSON when the owner clears them. The OCPP 1.6 CiString limits apply:
  vendor 20, model 20, serial 25, firmware 50, meter type 25, meter serial 25
  characters, printable ASCII only.

  meterType and meterSerialNumber previously used a "Manual" switch. Settings
  saved that way are migrated once so the BootNotification does not change.

  Background:
    Given the charge point identity is at factory defaults

  Scenario: Defaults are reported when nothing was overridden
    When the BootNotification identity is resolved
    Then every field reports its built-in default

  Scenario: An owner override replaces the default
    Given the owner saved vendor "Test Vendor" and model "Test Model"
    When the BootNotification identity is resolved
    Then the overridden vendor and model are reported

  Scenario: Saving the default value keeps following the default
    Given the owner saved the firmware version shown in the web UI unchanged
    When the firmware is upgraded
    Then the BootNotification reports the new firmware version

  Scenario: Clearing an optional field omits it from the BootNotification
    Given the owner cleared chargePointSerialNumber and firmwareVersion
    When the BootNotification identity is resolved
    Then both fields are omitted from the JSON

  Scenario: A required field can never be sent empty
    Given the owner submits an empty chargePointVendor
    Then the value is rejected as empty
    And a stored empty or blank override still resolves to the default

  Scenario: Values longer than the OCPP CiString limit are rejected
    Given the owner submits values one character over each field's limit
    Then each value is rejected as too long
    And values exactly at the limit are accepted

  Scenario: Non-printable characters are rejected
    Given the owner submits values containing control characters
    Then each value is rejected

  Scenario: Meter type and serial follow the same rules
    Given no meter override is stored
    When the BootNotification identity is resolved
    Then meterType is the EV meter name and meterSerialNumber is omitted
    And an owner override of either replaces the default
    And clearing meterType omits it from the BootNotification

  Scenario: Settings saved with the old Manual switch are migrated unchanged
    Given a device saved meter type and serial with the Manual switch on
    When the firmware with the new rules boots for the first time
    Then the entered values become overrides
    And blank entries, or anything saved with the switch off, follow the default
