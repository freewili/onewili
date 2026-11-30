// app_slots.cpp -- see app_slots.h.
#include "app_slots.h"

#include <string.h>

#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"

static const char* TAG = "app_slots";

static const esp_partition_t* slot_partition(uint8_t slot)
{
    if (slot >= BNOSE_APP_SLOT_COUNT) return nullptr;
    const esp_partition_subtype_t subtype = (slot == BNOSE_APP_SLOT_STOCK)
        ? ESP_PARTITION_SUBTYPE_APP_FACTORY
        : (esp_partition_subtype_t)(ESP_PARTITION_SUBTYPE_APP_OTA_0 + (slot - BNOSE_APP_SLOT_A));
    return esp_partition_find_first(ESP_PARTITION_TYPE_APP, subtype, nullptr);
}

static uint8_t partition_slot(const esp_partition_t* partition)
{
    if (partition == nullptr || partition->type != ESP_PARTITION_TYPE_APP)
        return BNOSE_APP_SLOT_NONE;
    if (partition->subtype == ESP_PARTITION_SUBTYPE_APP_FACTORY)
        return BNOSE_APP_SLOT_STOCK;
    const int index = (int)partition->subtype - (int)ESP_PARTITION_SUBTYPE_APP_OTA_0;
    if (index >= 0 && index < BNOSE_APP_SLOT_COUNT - 1)
        return (uint8_t)(BNOSE_APP_SLOT_A + index);
    return BNOSE_APP_SLOT_NONE;
}

bool app_slots_query(uint8_t slot, uint32_t hash_len,
                     bnose_app_slot_status_payload* out)
{
    if (slot >= BNOSE_APP_SLOT_COUNT) return false;
    memset(out, 0, sizeof(*out));
    out->slot = slot;
    out->running_slot = partition_slot(esp_ota_get_running_partition());
    out->boot_slot = partition_slot(esp_ota_get_boot_partition());

    const esp_partition_t* partition = slot_partition(slot);
    if (partition == nullptr) return true;      // a table without this slot
    out->flags |= BNOSE_APP_SLOT_FLAG_PRESENT;
    out->offset = partition->address;
    out->size = partition->size;

    esp_app_desc_t desc;
    if (esp_ota_get_partition_description(partition, &desc) == ESP_OK) {
        out->flags |= BNOSE_APP_SLOT_FLAG_APP;
        strlcpy(out->project_name, desc.project_name, sizeof(out->project_name));
        strlcpy(out->version, desc.version, sizeof(out->version));
    }

    if (hash_len != 0 && hash_len <= partition->size) {
        // For a data partition esp_partition_get_sha256() hashes exactly
        // `size` bytes from `address`; for an app partition it would return
        // the digest stored in the image instead, which is not what a host
        // comparing against the hash of a file needs.
        esp_partition_t span = *partition;
        span.type = ESP_PARTITION_TYPE_DATA;
        span.subtype = ESP_PARTITION_SUBTYPE_DATA_UNDEFINED;
        span.size = hash_len;
        if (esp_partition_get_sha256(&span, out->sha256) == ESP_OK)
            out->flags |= BNOSE_APP_SLOT_FLAG_HASHED;
    }
    return true;
}

bool app_slots_select(uint8_t slot)
{
    const esp_partition_t* partition = slot_partition(slot);
    if (partition == nullptr) return false;

    if (slot != BNOSE_APP_SLOT_STOCK) {
        // Verifies the image in the slot before it records the selection.
        const esp_err_t err = esp_ota_set_boot_partition(partition);
        if (err != ESP_OK)
            ESP_LOGW(TAG, "slot %u not selectable: %s", (unsigned)slot, esp_err_to_name(err));
        return err == ESP_OK;
    }

    // The bootloader starts the stock firmware when the boot selection names
    // nothing, so erasing it is the selection. This is also what the host does
    // through the ROM loader when a custom image does not answer.
    const esp_partition_t* otadata = esp_partition_find_first(
        ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_OTA, nullptr);
    if (otadata == nullptr) return true;        // no selection to clear
    const esp_err_t err = esp_partition_erase_range(otadata, 0, otadata->size);
    if (err != ESP_OK)
        ESP_LOGW(TAG, "boot selection not cleared: %s", esp_err_to_name(err));
    return err == ESP_OK;
}
