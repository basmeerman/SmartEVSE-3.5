/*
 * test_ocpp_boot_identity.c — Native tests for the owner-configurable charge
 * point identity reported in the OCPP 1.6 BootNotification.
 *
 * chargePointVendor, chargePointModel, chargePointSerialNumber and
 * firmwareVersion follow a built-in default until the owner saves a different
 * value. The cases that matter: defaults keep tracking the running firmware,
 * an override really replaces the default, the two required fields are never
 * sent empty, and cleared optional fields are omitted rather than sent blank.
 *
 * Feature file: features/ocpp_boot_identity.feature
 */

#include "test_framework.h"
#include "ocpp_logic.h"
#include <string.h>

#define DEF_VENDOR  "Stegen Electronics"
#define DEF_MODEL   "SmartEVSE"
#define DEF_SERIAL  "12345"
#define DEF_FW      "bm-2026.10.1"

/* ---- Resolution: what goes into the BootNotification ---- */

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-190
 * @scenario Defaults are reported when nothing was overridden
 * @given No field of the charge point identity has an owner override
 * @when Each BootNotification field is resolved
 * @then Every field reports its built-in default
 */
void test_boot_defaults_when_not_overridden(void) {
    TEST_ASSERT_EQUAL_STRING(DEF_VENDOR,
        ocpp_resolve_boot_field(OCPP_BOOT_CP_VENDOR, false, "", DEF_VENDOR));
    TEST_ASSERT_EQUAL_STRING(DEF_MODEL,
        ocpp_resolve_boot_field(OCPP_BOOT_CP_MODEL, false, "", DEF_MODEL));
    TEST_ASSERT_EQUAL_STRING(DEF_SERIAL,
        ocpp_resolve_boot_field(OCPP_BOOT_CP_SERIAL, false, "", DEF_SERIAL));
    TEST_ASSERT_EQUAL_STRING(DEF_FW,
        ocpp_resolve_boot_field(OCPP_BOOT_FW_VERSION, false, "", DEF_FW));
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-191
 * @scenario An owner override replaces the default
 * @given The owner saved vendor "Test Vendor" and model "Test Model"
 * @when Vendor and model are resolved
 * @then The overridden values are reported instead of the defaults
 */
void test_boot_override_replaces_default(void) {
    TEST_ASSERT_EQUAL_STRING("Test Vendor",
        ocpp_resolve_boot_field(OCPP_BOOT_CP_VENDOR, true, "Test Vendor", DEF_VENDOR));
    TEST_ASSERT_EQUAL_STRING("Test Model",
        ocpp_resolve_boot_field(OCPP_BOOT_CP_MODEL, true, "Test Model", DEF_MODEL));
    TEST_ASSERT_EQUAL_STRING("SN-TEST-1",
        ocpp_resolve_boot_field(OCPP_BOOT_CP_SERIAL, true, "SN-TEST-1", DEF_SERIAL));
    TEST_ASSERT_EQUAL_STRING("9.9.9-test",
        ocpp_resolve_boot_field(OCPP_BOOT_FW_VERSION, true, "9.9.9-test", DEF_FW));
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-192
 * @scenario Clearing an optional field omits it from the BootNotification
 * @given The owner cleared chargePointSerialNumber and firmwareVersion
 * @when Both fields are resolved
 * @then Both resolve to NULL, which MicroOcpp's ChargerCredentials omits
 */
void test_boot_cleared_optional_field_is_omitted(void) {
    TEST_ASSERT_TRUE(ocpp_resolve_boot_field(OCPP_BOOT_CP_SERIAL, true, "", DEF_SERIAL) == NULL);
    TEST_ASSERT_TRUE(ocpp_resolve_boot_field(OCPP_BOOT_FW_VERSION, true, "", DEF_FW) == NULL);
    TEST_ASSERT_TRUE(ocpp_resolve_boot_field(OCPP_BOOT_CP_SERIAL, true, NULL, DEF_SERIAL) == NULL);
    /* Whitespace only is a typo, not a value */
    TEST_ASSERT_TRUE(ocpp_resolve_boot_field(OCPP_BOOT_FW_VERSION, true, "  ", DEF_FW) == NULL);
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-193
 * @scenario A required field can never be sent empty
 * @given An empty or blank override is stored for vendor and model (e.g. NVS
 *        written by an older build or edited by hand)
 * @when Vendor and model are resolved
 * @then Both fall back to the default — OCPP 1.6 requires them
 */
void test_boot_required_field_falls_back_when_blank(void) {
    TEST_ASSERT_EQUAL_STRING(DEF_VENDOR,
        ocpp_resolve_boot_field(OCPP_BOOT_CP_VENDOR, true, "", DEF_VENDOR));
    TEST_ASSERT_EQUAL_STRING(DEF_MODEL,
        ocpp_resolve_boot_field(OCPP_BOOT_CP_MODEL, true, " \t", DEF_MODEL));
    TEST_ASSERT_EQUAL_STRING(DEF_MODEL,
        ocpp_resolve_boot_field(OCPP_BOOT_CP_MODEL, true, NULL, DEF_MODEL));
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-194
 * @scenario An empty default for an optional field is omitted, not sent blank
 * @given No override and an empty default (e.g. serial not yet known)
 * @when The optional field is resolved
 * @then It resolves to NULL so the field is omitted
 */
void test_boot_empty_default_optional_is_omitted(void) {
    TEST_ASSERT_TRUE(ocpp_resolve_boot_field(OCPP_BOOT_CP_SERIAL, false, "", "") == NULL);
    TEST_ASSERT_TRUE(ocpp_resolve_boot_field(OCPP_BOOT_FW_VERSION, false, "", NULL) == NULL);
}

/* ---- Storing: override or follow the default ---- */

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-195
 * @scenario Saving the default value keeps following the default
 * @given The web UI shows the current firmware version and the owner saves the
 *        OCPP section without touching it
 * @when The firmware later changes version
 * @then No override is stored, so the BootNotification reports the new version
 */
void test_boot_saving_default_is_not_an_override(void) {
    TEST_ASSERT_FALSE(ocpp_boot_field_is_override(DEF_FW, DEF_FW));
    /* After an upgrade the field resolves to the new default */
    TEST_ASSERT_EQUAL_STRING("bm-2026.12.1",
        ocpp_resolve_boot_field(OCPP_BOOT_FW_VERSION, false, "", "bm-2026.12.1"));
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-196
 * @scenario A value differing from the default is stored as an override
 * @given The owner changes a field, or clears an optional one
 * @when The submitted value is compared with the default
 * @then It is an override — including the empty value that means "omit"
 */
void test_boot_different_value_is_an_override(void) {
    TEST_ASSERT_TRUE(ocpp_boot_field_is_override("Test Vendor", DEF_VENDOR));
    TEST_ASSERT_TRUE(ocpp_boot_field_is_override("", DEF_SERIAL));
    TEST_ASSERT_TRUE(ocpp_boot_field_is_override("x", NULL));
    TEST_ASSERT_FALSE(ocpp_boot_field_is_override("", NULL));
    TEST_ASSERT_FALSE(ocpp_boot_field_is_override(NULL, ""));
}

/* ---- Validation ---- */

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-197
 * @scenario A required field submitted empty is rejected
 * @given The owner submits an empty or blank chargePointVendor or chargePointModel
 * @when The value is validated
 * @then It is rejected as empty; optional fields accept empty (= omit)
 */
void test_boot_validate_required_empty(void) {
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_EMPTY, ocpp_validate_boot_field(OCPP_BOOT_CP_VENDOR, ""));
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_EMPTY, ocpp_validate_boot_field(OCPP_BOOT_CP_VENDOR, NULL));
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_EMPTY, ocpp_validate_boot_field(OCPP_BOOT_CP_MODEL, "   "));
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_OK, ocpp_validate_boot_field(OCPP_BOOT_CP_SERIAL, ""));
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_OK, ocpp_validate_boot_field(OCPP_BOOT_FW_VERSION, ""));
}

static void assert_limit(ocpp_boot_field_t field, size_t max) {
    char buf[64];
    TEST_ASSERT_TRUE(max + 2 <= sizeof(buf));
    memset(buf, 'A', max);
    buf[max] = '\0';
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_OK, ocpp_validate_boot_field(field, buf));
    buf[max] = 'A';
    buf[max + 1] = '\0';
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_TOO_LONG, ocpp_validate_boot_field(field, buf));
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-198
 * @scenario Values longer than the OCPP CiString limit are rejected
 * @given Values exactly at, and one character over, each field's limit
 *        (vendor 20, model 20, serial 25, firmware 50)
 * @when Each value is validated
 * @then At the limit is accepted, over the limit is rejected as too long
 */
void test_boot_validate_length_limits(void) {
    TEST_ASSERT_EQUAL_INT(20, (int)ocpp_boot_field_max_len(OCPP_BOOT_CP_VENDOR));
    TEST_ASSERT_EQUAL_INT(20, (int)ocpp_boot_field_max_len(OCPP_BOOT_CP_MODEL));
    TEST_ASSERT_EQUAL_INT(25, (int)ocpp_boot_field_max_len(OCPP_BOOT_CP_SERIAL));
    TEST_ASSERT_EQUAL_INT(50, (int)ocpp_boot_field_max_len(OCPP_BOOT_FW_VERSION));
    assert_limit(OCPP_BOOT_CP_VENDOR, 20);
    assert_limit(OCPP_BOOT_CP_MODEL, 20);
    assert_limit(OCPP_BOOT_CP_SERIAL, 25);
    assert_limit(OCPP_BOOT_FW_VERSION, 50);
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-199
 * @scenario Non-printable characters are rejected
 * @given Values containing a newline, a tab, or a non-ASCII byte
 * @when Each is validated
 * @then All are rejected before they can reach the BootNotification JSON
 */
void test_boot_validate_rejects_control_characters(void) {
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_BAD_CHARS, ocpp_validate_boot_field(OCPP_BOOT_CP_VENDOR, "Ven\ndor"));
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_BAD_CHARS, ocpp_validate_boot_field(OCPP_BOOT_CP_MODEL, "Mo\tdel"));
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_BAD_CHARS, ocpp_validate_boot_field(OCPP_BOOT_FW_VERSION, "v1\xC3\xA9"));
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_OK, ocpp_validate_boot_field(OCPP_BOOT_CP_SERIAL, "SN-01 /x.y_z"));
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-200
 * @scenario An unknown field index is handled safely
 * @given A field index outside the enum
 * @when It is validated, measured and resolved
 * @then Validation fails, max length is 0 and resolution returns NULL
 */
void test_boot_unknown_field_is_safe(void) {
    ocpp_boot_field_t bogus = (ocpp_boot_field_t)OCPP_BOOT_FIELD_COUNT;
    TEST_ASSERT_EQUAL_INT(0, (int)ocpp_boot_field_max_len(bogus));
    TEST_ASSERT_TRUE(ocpp_validate_boot_field(bogus, "x") != OCPP_VALIDATE_OK);
    TEST_ASSERT_TRUE(ocpp_resolve_boot_field(bogus, true, "x", "y") == NULL);
}

/* ---- Meter type and meter serial: same rules as the other fields ---- */

#define DEF_METER "Eastron3P"

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-201
 * @scenario Meter fields report their defaults when nothing was overridden
 * @given No meter override; the EV meter is an Eastron 3-phase and the meter
 *        serial has no default (it cannot be read over Modbus)
 * @when meterType and meterSerialNumber are resolved
 * @then meterType is the EV meter name and meterSerialNumber is omitted
 */
void test_boot_meter_defaults(void) {
    TEST_ASSERT_EQUAL_STRING(DEF_METER,
        ocpp_resolve_boot_field(OCPP_BOOT_METER_TYPE, false, "", DEF_METER));
    TEST_ASSERT_TRUE(ocpp_resolve_boot_field(OCPP_BOOT_METER_SERIAL, false, "", "") == NULL);
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-202
 * @scenario An owner override replaces the meter defaults
 * @given The owner saved the type-plate designation and serial
 * @when meterType and meterSerialNumber are resolved
 * @then Both owner values are reported
 */
void test_boot_meter_override(void) {
    TEST_ASSERT_EQUAL_STRING("Eastron SDM72D-M-MID",
        ocpp_resolve_boot_field(OCPP_BOOT_METER_TYPE, true, "Eastron SDM72D-M-MID", DEF_METER));
    TEST_ASSERT_EQUAL_STRING("21051234",
        ocpp_resolve_boot_field(OCPP_BOOT_METER_SERIAL, true, "21051234", ""));
    TEST_ASSERT_TRUE(ocpp_boot_field_is_override("21051234", ""));
    TEST_ASSERT_FALSE(ocpp_boot_field_is_override(DEF_METER, DEF_METER));
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-203
 * @scenario Clearing meterType omits it from the BootNotification
 * @given The owner cleared the meter type shown in the web UI
 * @when meterType is resolved
 * @then It is omitted — meterType is optional in OCPP 1.6, like the other
 *       optional identity fields
 */
void test_boot_meter_type_cleared_is_omitted(void) {
    TEST_ASSERT_TRUE(ocpp_boot_field_is_override("", DEF_METER));
    TEST_ASSERT_TRUE(ocpp_resolve_boot_field(OCPP_BOOT_METER_TYPE, true, "", DEF_METER) == NULL);
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-204
 * @scenario Meter fields are validated like the other optional fields
 * @given Meter values empty, at 25 characters, over 25, and with a newline
 * @when Each is validated
 * @then Empty and 25 chars are accepted, longer and control characters rejected
 */
void test_boot_meter_validate(void) {
    TEST_ASSERT_EQUAL_INT(25, (int)ocpp_boot_field_max_len(OCPP_BOOT_METER_TYPE));
    TEST_ASSERT_EQUAL_INT(25, (int)ocpp_boot_field_max_len(OCPP_BOOT_METER_SERIAL));
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_OK, ocpp_validate_boot_field(OCPP_BOOT_METER_TYPE, ""));
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_OK, ocpp_validate_boot_field(OCPP_BOOT_METER_SERIAL, ""));
    assert_limit(OCPP_BOOT_METER_TYPE, 25);
    assert_limit(OCPP_BOOT_METER_SERIAL, 25);
    TEST_ASSERT_EQUAL_INT(OCPP_VALIDATE_BAD_CHARS,
        ocpp_validate_boot_field(OCPP_BOOT_METER_SERIAL, "2105\n1234"));
}

/* ---- Migration from the old "Manual" switch ---- */

#define BIT(f) ((uint8_t)(1u << (f)))

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-205
 * @scenario Values saved with the Manual switch on become overrides
 * @given A device stored meter type and serial with Manual on
 * @when The new firmware migrates the setting on first boot
 * @then Both meter fields are flagged as overridden, so the same values are sent
 */
void test_boot_migrate_manual_on(void) {
    TEST_ASSERT_EQUAL_INT(BIT(OCPP_BOOT_METER_TYPE) | BIT(OCPP_BOOT_METER_SERIAL),
        ocpp_migrate_meter_manual(true, "Eastron SDM72D-M-MID", "21051234"));
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-206
 * @scenario Blank entries saved with Manual on keep following the default
 * @given Manual was on but the type (or the serial) was blank
 * @when The setting is migrated
 * @then The blank field is not an override — the old firmware sent the default
 *       name for a blank type and omitted a blank serial, and so does the new one
 */
void test_boot_migrate_blank_entries_follow_default(void) {
    TEST_ASSERT_EQUAL_INT(BIT(OCPP_BOOT_METER_SERIAL),
        ocpp_migrate_meter_manual(true, "  ", "21051234"));
    TEST_ASSERT_EQUAL_INT(BIT(OCPP_BOOT_METER_TYPE),
        ocpp_migrate_meter_manual(true, "Eastron SDM72D-M-MID", ""));
    TEST_ASSERT_EQUAL_INT(0, ocpp_migrate_meter_manual(true, NULL, NULL));
}

/*
 * @feature OCPP Boot Identity
 * @req REQ-OCPP-207
 * @scenario Values saved with the Manual switch off are not reported
 * @given Values were typed but Manual was off
 * @when The setting is migrated
 * @then No override is set — the old firmware ignored them, so does the new one
 */
void test_boot_migrate_manual_off(void) {
    TEST_ASSERT_EQUAL_INT(0, ocpp_migrate_meter_manual(false, "Eastron SDM72D-M-MID", "21051234"));
}

int main(void) {
    TEST_SUITE_BEGIN("OCPP Boot Identity");

    RUN_TEST(test_boot_defaults_when_not_overridden);
    RUN_TEST(test_boot_override_replaces_default);
    RUN_TEST(test_boot_cleared_optional_field_is_omitted);
    RUN_TEST(test_boot_required_field_falls_back_when_blank);
    RUN_TEST(test_boot_empty_default_optional_is_omitted);
    RUN_TEST(test_boot_saving_default_is_not_an_override);
    RUN_TEST(test_boot_different_value_is_an_override);
    RUN_TEST(test_boot_validate_required_empty);
    RUN_TEST(test_boot_validate_length_limits);
    RUN_TEST(test_boot_validate_rejects_control_characters);
    RUN_TEST(test_boot_unknown_field_is_safe);
    RUN_TEST(test_boot_meter_defaults);
    RUN_TEST(test_boot_meter_override);
    RUN_TEST(test_boot_meter_type_cleared_is_omitted);
    RUN_TEST(test_boot_meter_validate);
    RUN_TEST(test_boot_migrate_manual_on);
    RUN_TEST(test_boot_migrate_blank_entries_follow_default);
    RUN_TEST(test_boot_migrate_manual_off);

    TEST_SUITE_RESULTS();
}
