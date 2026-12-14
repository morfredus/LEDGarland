/**
 * @file nvs_store.h
 * @brief Enveloppe RAII autour de l'API NVS (stockage persistant clé/valeur)
 *
 * Évite de répéter nvs_open / nvs_close / gestion d'erreur dans chaque module.
 *
 * @code
 * NvsStore nvs("garland", NvsStore::ReadOnly);
 * uint8_t mode = 0;
 * if (nvs && nvs.get("mode", mode)) { ... }
 * @endcode
 */
#ifndef NVS_STORE_H
#define NVS_STORE_H

#include <cstddef>
#include <cstdint>
#include <nvs.h>

class NvsStore {
public:
    enum Access { ReadOnly, ReadWrite };

    /** @brief Ouvre l'espace de noms ; vérifier le succès avec `if (store)`. */
    NvsStore(const char* ns, Access access)
        : ok_(nvs_open(ns, access == ReadOnly ? NVS_READONLY : NVS_READWRITE, &handle_) == ESP_OK) {}

    ~NvsStore() { if (ok_) nvs_close(handle_); }

    NvsStore(const NvsStore&) = delete;
    NvsStore& operator=(const NvsStore&) = delete;

    /** @return true si l'espace de noms est ouvert */
    explicit operator bool() const { return ok_; }

    /** @name Lecture : retourne true et écrit dans `value` si la clé existe */
    ///@{
    bool get(const char* key, uint8_t& value)  const { return ok_ && nvs_get_u8(handle_, key, &value)  == ESP_OK; }
    bool get(const char* key, uint32_t& value) const { return ok_ && nvs_get_u32(handle_, key, &value) == ESP_OK; }
    bool get(const char* key, int32_t& value)  const { return ok_ && nvs_get_i32(handle_, key, &value) == ESP_OK; }
    /** @param size taille du buffer, octet nul inclus */
    bool getString(const char* key, char* buffer, size_t size) const {
        return ok_ && nvs_get_str(handle_, key, buffer, &size) == ESP_OK;
    }
    ///@}

    /** @name Écriture : à valider avec commit() */
    ///@{
    void set(const char* key, uint8_t value)  { if (ok_) nvs_set_u8(handle_, key, value); }
    void set(const char* key, uint32_t value) { if (ok_) nvs_set_u32(handle_, key, value); }
    void set(const char* key, int32_t value)  { if (ok_) nvs_set_i32(handle_, key, value); }
    void setString(const char* key, const char* value) { if (ok_) nvs_set_str(handle_, key, value); }
    ///@}

    /** @return true si les écritures ont été validées en flash */
    bool commit() { return ok_ && nvs_commit(handle_) == ESP_OK; }

private:
    nvs_handle_t handle_ = 0;
    bool ok_;
};

#endif // NVS_STORE_H
