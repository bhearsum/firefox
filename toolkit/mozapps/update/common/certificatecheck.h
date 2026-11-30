/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef CERTIFICATECHECK_H_
#define CERTIFICATECHECK_H_

#include <windows.h>
#include <wincrypt.h>

DWORD VerifyCertificateTrustForFile(LPCWSTR filePath);

#endif
