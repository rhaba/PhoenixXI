# Signing releases (Microsoft Artifact Signing)

`tools\release.ps1` signs `FarplaneUI.dll`, the installer and its uninstaller with Microsoft Artifact Signing
(formerly Trusted Signing). A signed, timestamped installer is what lets Windows SmartScreen and Defender treat
FarplaneUI as software from a known publisher. Unsigned builds were being flagged as
`Trojan:Win32/Wacatac.B!ml`: a machine-learning guess, not a match to known malware.

No Defender or SmartScreen exception is needed on any machine, and none should be added.

## One-time setup

1. **Azure subscription.** Any pay-as-you-go subscription. Artifact Signing's Basic tier is a monthly fee.
2. **Artifact Signing account.** In the Azure portal create an *Artifact Signing account*. Note its **region**:
   the endpoint must match it, e.g. East US is `https://eus.codesigning.azure.net`, West US 2 is
   `https://wus2.codesigning.azure.net`, West Europe is `https://weu.codesigning.azure.net`.
3. **Identity validation.** In the account, request identity validation (*Organization* for a business, such as
   Parlay Technology, or *Individual*). Microsoft checks the documents; this can take a few days. The validated
   name is the publisher Windows shows, so it is worth keeping `AppPublisher` in `installer\FarplaneUI.iss` in step
   with it.
4. **Certificate profile.** Once validated, create a *Public Trust* certificate profile on that validation.
5. **Role.** Give whoever signs (your user, or a service principal for CI) the
   **Artifact Signing Certificate Profile Signer** role on the account.
6. **Fill in `tools\signing.json`:**
   ```json
   {
     "Endpoint": "https://eus.codesigning.azure.net",
     "CodeSigningAccountName": "<account name>",
     "CertificateProfileName": "<profile name>"
   }
   ```
   These are names, not secrets: the file is committed.

## On the release machine

- .NET 10 runtime (x64): `winget install Microsoft.DotNet.Runtime.10`
- Azure CLI: `winget install Microsoft.AzureCLI`, then `az login` as the identity with the Signer role.
  (CI instead sets `AZURE_CLIENT_ID`, `AZURE_CLIENT_SECRET` and `AZURE_TENANT_ID` for a service principal.)
- The Windows SDK's `signtool.exe` (installed with the Visual Studio C++ build tools).

The script fetches Microsoft's signing client (`Microsoft.ArtifactSigning.Client`, pinned by
`-SigningClientVersion`) from NuGet into `out\cache`, checks it is signed by Microsoft, and checks all of the
above before it builds anything.

## Releasing

```powershell
tools\release.ps1            # signed build in release\<version>\
tools\release.ps1 -Publish   # signed build, then published
tools\release.ps1 -Unsigned  # unsigned build, for a local test
tools\release.ps1 -Publish -Unsigned  # unsigned build, published: only until identity validation is through
```

After the first signed release, submit the installer at the Microsoft Security Intelligence portal
(*Submit a file* > *Software developer* > *Incorrectly detected*) so the old `Wacatac.B!ml` verdict is cleared.
Keep signing every release with the same profile: reputation builds on the signer, and later versions stop being
questioned at all.
