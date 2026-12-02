# Reference Manifest

All references remain at their original locations and are treated as read-only. No firmware image or third-party driver binary is copied into this workspace unless a specific analysis record identifies it.

## Primary binary references

| Reference | Location | Use | Integrity rule |
|---|---|---|---|
| Original signed FFU | `C:\Users\USER\Desktop\woa\RM1116_1078.0053.10586.13169.15415.034DFC_retail_prod_signed.ffu` | Original firmware provenance | Never modify or flash |
| Extracted VHDX | `C:\Users\USER\Desktop\woa\RM1116_Lumia950XL.vhdx` | Additional firmware/configuration lookup | Never modify or mount read-write |
| Extracted MainOS drivers | `C:\Users\USER\Desktop\woa\MainOS-drivers` | Primary original-driver reverse engineering | Read-only |
| Downloaded WOA drivers | `C:\Users\USER\Desktop\Lumia\WOA.Deployer\Downloaded` | Secondary implementation and packaging comparison | Read-only |

## Existing installations

Ghidra, REA, MSVC, SDK, WDK, and WinDbg paths and versions are recorded in `documentation/development/BUILD_ENVIRONMENT.md`.

## Public architecture references

- Microsoft, **Universal Camera Driver Design Guide for Windows 10**: <https://learn.microsoft.com/windows-hardware/drivers/stream/windows-10-technical-preview-camera-drivers-design-guide>. It specifies a WDM AVStream minidriver for the universal camera model.
- Microsoft, **Initializing an AVStream Minidriver**: <https://learn.microsoft.com/windows-hardware/drivers/stream/initializing-an-avstream-minidriver>.
- Microsoft, **AVStream Descriptors**: <https://learn.microsoft.com/windows-hardware/drivers/stream/avstream-descriptors>.
- Microsoft, **`KsInitializeDriver`**: <https://learn.microsoft.com/windows-hardware/drivers/ddi/ks/nf-ks-ksinitializedriver>.
- Microsoft, **`KSDEVICE_DISPATCH`**: <https://learn.microsoft.com/windows-hardware/drivers/ddi/ks/ns-ks-_ksdevice_dispatch>.

The Microsoft `avssamp` project was consulted only to confirm current WDM project and `KsInitializeDriver` conventions. The Stage 1 implementation in this workspace was written independently and does not contain the sample's synthetic image, audio, filter, or streaming code.

## Prohibited workspace

`C:\Users\USER\Desktop\Windows11Mobile-Drivers` belongs to a separate workflow. It is not a development input or output for this project and has not been modified.
