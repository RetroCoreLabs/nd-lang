# OREG Formation Pipeline

---
[< Register Model](09-registers.md) | [Index](index.md) | [Char Pointer System >](11-charptr.md)
---

OREG (Offset + REGister) nodes represent memory accesses like `variable ,b -5`
(B-relative addressing). This section explains how PCC creates them.

```mermaid
sequenceDiagram
    participant P1 as Pass 1
    participant Canon as canon()
    participant Oreg2 as oreg2()
    participant NotOff as notoff()
    participant Make as ormake()
    participant Star as offstar()

    P1->>Canon: UMUL(PLUS(REG_B, ICON_off))
    Canon->>Oreg2: Try to form OREG
    Oreg2->>NotOff: Is offset legal?
    alt offset in [-128, 127]
        NotOff-->>Oreg2: Yes (0)
        Oreg2->>Make: Convert to OREG
        Make-->>Canon: OREG(B, offset)
    else offset out of range
        NotOff-->>Oreg2: No (1)
        Note over Star: offstar() loads<br/>address into register
    end
```

## Offset Limits

ND-100 B-relative addressing uses an 8-bit signed displacement: **[-128, 127]**.

- **Near zone**: offsets within the limit -> direct B-relative OREG
- **Far zone**: offsets outside the limit -> spill mechanism redirects to static area

See [Spill Mechanism](12-spill.md) for how far-zone accesses are handled.

---
[< Register Model](09-registers.md) | [Index](index.md) | [Char Pointer System >](11-charptr.md)
