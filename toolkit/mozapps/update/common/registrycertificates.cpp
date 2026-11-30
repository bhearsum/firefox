/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include <windows.h>

#include "registrycertificates.h"
#include "pathhash.h"
#include "updatecommon.h"
#include "updatehelper.h"

/**
 * Verifies that the registry key for the installation exists and that the
 * file at filePath has a trusted Authenticode signature.
 *
 * @param  basePathForUpdate
 *         The installation directory, used to find its registry key.
 * @param  filePath
 *         The file path of the application to check if allowed.
 * @param  allowFallbackKeySkip
 *         When this is TRUE the fallback registry key can be used to skip the
 *         certificate check.  This is the default since the fallback registry
 *         key is located under HKEY_LOCAL_MACHINE which can't be written to by
 *         a low integrity process.
 *         Note: The maintenance service binary can be used to perform this
 *               check for testing or troubleshooting.
 *         Note: When this is `TRUE` and we are building with
 *               `DISABLE_UPDATER_AUTHENTICODE_CHECK`, this function will
 *               unconditionally return `TRUE` since that flag is meant to
 *               disable specifically this. We don't fall through in the `FALSE`
 *               case since currently the only time when we don't allow the
 *               fallback key is when we are running this for debugging purposes
 *               and, in that case, it's more helpful if we return something
 *               meaningful here.
 *
 * @return TRUE if the registry key exists and the binary is trusted.
 */
BOOL DoesBinaryMatchAllowedCertificates(LPCWSTR basePathForUpdate,
                                        LPCWSTR filePath,
                                        BOOL allowFallbackKeySkip) {
#ifdef DISABLE_UPDATER_AUTHENTICODE_CHECK
  if (allowFallbackKeySkip) {
    LOG_WARN(("Skipping authenticode check"));
    return TRUE;
  } else {
    LOG(("Performing a diagnostic authenticode check"));
  }
#endif

  WCHAR maintenanceServiceKey[MAX_PATH + 1];
  if (!CalculateRegistryPathFromFilePath(basePathForUpdate,
                                         maintenanceServiceKey)) {
    return FALSE;
  }

  // We use KEY_WOW64_64KEY to always force 64-bit view.
  // The user may have both x86 and x64 applications installed
  // which each register information.  We need a consistent place
  // to put that information in and hence why we always
  // force the non redirected registry under Wow6432Node.
  // This flag is ignored on 32bit systems.
  HKEY baseKey;
  LONG retCode = RegOpenKeyExW(HKEY_LOCAL_MACHINE, maintenanceServiceKey, 0,
                               KEY_READ | KEY_WOW64_64KEY, &baseKey);
  if (retCode != ERROR_SUCCESS) {
    LOG_WARN(("Could not open key.  (%ld)", retCode));
    // Our tests run with a different apply directory for each test.
    // We use this registry key on our test machines instead of the
    // installation-specific key.
    retCode = RegOpenKeyExW(HKEY_LOCAL_MACHINE, TEST_ONLY_FALLBACK_KEY_PATH, 0,
                            KEY_READ | KEY_WOW64_64KEY, &baseKey);
    if (retCode != ERROR_SUCCESS) {
      LOG_WARN(("Could not open fallback key.  (%ld)", retCode));
      return FALSE;
    } else if (allowFallbackKeySkip) {
      LOG_WARN(
          ("Fallback key present, skipping VerifyCertificateTrustForFile "
           "check."));
      RegCloseKey(baseKey);
      return TRUE;
    }
  }

  RegCloseKey(baseKey);

  retCode = VerifyCertificateTrustForFile(filePath);
  if (retCode != ERROR_SUCCESS) {
    LOG_WARN(("Error on certificate trust check.  (%ld)", retCode));
    return FALSE;
  }

  return TRUE;
}
