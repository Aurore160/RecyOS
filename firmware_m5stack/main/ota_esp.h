#pragma once
/* Validation d'une mise a jour du firmware (double partition OTA, retour arriere actif : CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE).
 * Une image recue par OTA demarre « a verifier » : si elle n'est pas declaree bonne avant le redemarrage suivant, le bootloader revient a l'ancienne.
 * Appelee une fois par la tache logique, apres OTA_VALIDATION_APRES_MS de fonctionnement sain. Sans effet pour une image flashee par USB. */
void ota_esp_valider(void);
