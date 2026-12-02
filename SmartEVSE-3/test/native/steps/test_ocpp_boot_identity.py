"""
Step definitions for ocpp_boot_identity.feature

Maps Gherkin scenarios to the C test binary ``test_ocpp_boot_identity``.
Each scenario verifies the BootNotification charge point identity rules by
checking specific C test function results.

C binary: build/test_ocpp_boot_identity
"""

from pytest_bdd import scenario, given, when, then

from conftest import check_specific_test

BINARY = "test_ocpp_boot_identity"
FEATURE = "../features/ocpp_boot_identity.feature"


# ---------------------------------------------------------------------------
# Scenarios
# ---------------------------------------------------------------------------

@scenario(FEATURE, "Defaults are reported when nothing was overridden")
def test_defaults_reported():
    pass


@scenario(FEATURE, "An owner override replaces the default")
def test_override_replaces_default():
    pass


@scenario(FEATURE, "Saving the default value keeps following the default")
def test_saving_default_follows_default():
    pass


@scenario(FEATURE, "Clearing an optional field omits it from the BootNotification")
def test_cleared_optional_omitted():
    pass


@scenario(FEATURE, "A required field can never be sent empty")
def test_required_never_empty():
    pass


@scenario(FEATURE, "Values longer than the OCPP CiString limit are rejected")
def test_length_limits():
    pass


@scenario(FEATURE, "Non-printable characters are rejected")
def test_control_characters():
    pass


@scenario(FEATURE, "Meter type and serial follow the same rules")
def test_meter_fields_same_rules():
    pass


@scenario(FEATURE, "Settings saved with the old Manual switch are migrated unchanged")
def test_meter_manual_migration():
    pass


# ---------------------------------------------------------------------------
# Given steps
# ---------------------------------------------------------------------------

@given("the charge point identity is at factory defaults")
def identity_defaults(context):
    context["overrides"] = {}


@given('the owner saved vendor "Test Vendor" and model "Test Model"')
def saved_vendor_model(context):
    context["overrides"] = {"vendor": "Test Vendor", "model": "Test Model"}


@given("the owner saved the firmware version shown in the web UI unchanged")
def saved_firmware_unchanged(context):
    context["saved_default"] = True


@given("the owner cleared chargePointSerialNumber and firmwareVersion")
def cleared_optional(context):
    context["cleared"] = ("serial", "firmware")


@given("the owner submits an empty chargePointVendor")
def submit_empty_vendor(context):
    context["submitted"] = ""


@given("the owner submits values one character over each field's limit")
def submit_too_long(context):
    context["submitted"] = "too_long"


@given("the owner submits values containing control characters")
def submit_control_chars(context):
    context["submitted"] = "control"


# ---------------------------------------------------------------------------
# When steps
# ---------------------------------------------------------------------------

@when("the BootNotification identity is resolved")
def identity_resolved(context):
    context["resolved"] = True


@when("the firmware is upgraded")
def firmware_upgraded(context):
    context["upgraded"] = True


# ---------------------------------------------------------------------------
# Then steps
# ---------------------------------------------------------------------------

@then("every field reports its built-in default")
def check_defaults():
    assert check_specific_test(BINARY, "test_boot_defaults_when_not_overridden")


@then("the overridden vendor and model are reported")
def check_override():
    assert check_specific_test(BINARY, "test_boot_override_replaces_default")


@then("the BootNotification reports the new firmware version")
def check_follows_default():
    assert check_specific_test(BINARY, "test_boot_saving_default_is_not_an_override")
    assert check_specific_test(BINARY, "test_boot_different_value_is_an_override")


@then("both fields are omitted from the JSON")
def check_omitted():
    assert check_specific_test(BINARY, "test_boot_cleared_optional_field_is_omitted")
    assert check_specific_test(BINARY, "test_boot_empty_default_optional_is_omitted")


@then("the value is rejected as empty")
def check_rejected_empty():
    assert check_specific_test(BINARY, "test_boot_validate_required_empty")


@then("a stored empty or blank override still resolves to the default")
def check_required_fallback():
    assert check_specific_test(BINARY, "test_boot_required_field_falls_back_when_blank")


@then("each value is rejected as too long")
def check_too_long():
    assert check_specific_test(BINARY, "test_boot_validate_length_limits")


@then("values exactly at the limit are accepted")
def check_at_limit():
    assert check_specific_test(BINARY, "test_boot_validate_length_limits")


@then("each value is rejected")
def check_bad_chars():
    assert check_specific_test(BINARY, "test_boot_validate_rejects_control_characters")
    assert check_specific_test(BINARY, "test_boot_unknown_field_is_safe")


@given("no meter override is stored")
def no_meter_override(context):
    context["overrides"] = {}


@given("a device saved meter type and serial with the Manual switch on")
def legacy_manual_on(context):
    context["legacy_manual"] = True


@when("the firmware with the new rules boots for the first time")
def first_boot_new_rules(context):
    context["migrated"] = True


@then("meterType is the EV meter name and meterSerialNumber is omitted")
def check_meter_defaults():
    assert check_specific_test(BINARY, "test_boot_meter_defaults")


@then("an owner override of either replaces the default")
def check_meter_override():
    assert check_specific_test(BINARY, "test_boot_meter_override")


@then("clearing meterType omits it from the BootNotification")
def check_meter_type_cleared():
    assert check_specific_test(BINARY, "test_boot_meter_type_cleared_is_omitted")
    assert check_specific_test(BINARY, "test_boot_meter_validate")


@then("the entered values become overrides")
def check_migration_manual_on():
    assert check_specific_test(BINARY, "test_boot_migrate_manual_on")


@then("blank entries, or anything saved with the switch off, follow the default")
def check_migration_defaults():
    assert check_specific_test(BINARY, "test_boot_migrate_blank_entries_follow_default")
    assert check_specific_test(BINARY, "test_boot_migrate_manual_off")
