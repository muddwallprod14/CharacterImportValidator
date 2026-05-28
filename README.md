# Character Import Validator — Unreal Engine 5.4 C++ Plugin

A production-grade Unreal Editor plugin that validates SkeletalMesh imports against configurable studio rules. Catches skeleton hierarchy issues, non-uniform bone scale, LOD budget violations, material slot problems, and missing physics assets **before they reach production**.

Built as an example of character pipeline tooling at scale — the kind of automated validation that catches errors when teams import hundreds of characters per week.

## Problem

When multiple artists import characters from different DCCs (Maya, Blender, ZBrush → Unreal), inconsistencies accumulate:
- Bones named differently or parented incorrectly
- Non-uniform scale baked into the skeleton
- Missing LODs or LODs over vertex budget
- Wrong material slot names breaking material assignment automation
- Missing PhysicsAssets causing ragdoll failures at runtime

Manual QA doesn't scale. This tool does.

## What It Checks

| Rule | Severity | What It Catches |
|------|----------|-----------------|
| **Skeleton Hierarchy** | Error | Missing bones, wrong parent chain vs studio template |
| **Bone Scale** | Error/Warning | Non-uniform scale on any bone |
| **LOD Setup** | Error/Warning | LOD count below minimum, vertex count over budget per LOD |
| **Material Slots** | Error/Warning | Slot count over limit, missing required slots, null materials |
| **Physics Asset** | Error/Warning | No PhysicsAsset assigned, missing bodies on key bones |
| **Naming Convention** | Warning | Asset doesn't match prefix (e.g. `SK_`) |

## Features

- **Dockable Editor panel** (Tools → Pipeline → Character Import Validator)
- **Red/Yellow/Green** severity per check with fix suggestions
- **JSON config** (`Config/ValidationRules.json`) — studio-specific, no recompile needed
- **Export JSON report** — integrates with CI/CD for automated gating
- **Extensible rule system** — add new `IValidationRule` subclasses without touching existing code

## Architecture

```
CharacterImportValidator/
├── CharacterImportValidator.uplugin
├── Config/
│   └── ValidationRules.json          # Studio rules (editable)
├── Source/CharacterImportValidator/
│   ├── Public/
│   │   ├── CharacterImportValidatorModule.h
│   │   ├── CharacterValidator.h      # Core validation orchestrator
│   │   ├── ValidationRule.h          # Rule interface + result types
│   │   ├── ValidationConfig.h        # JSON config loader
│   │   └── SValidatorPanel.h         # Slate UI
│   └── Private/
│       ├── CharacterImportValidatorModule.cpp
│       ├── CharacterValidator.cpp     # Rule implementations
│       ├── ValidationConfig.cpp       # Config parsing
│       └── SValidatorPanel.cpp        # Editor UI
└── README.md
```

## Usage

1. Copy plugin folder to your project's `Plugins/` directory
2. Regenerate project files and compile
3. Open **Tools → Pipeline → Character Import Validator**
4. Click **Select Asset** → pick a SkeletalMesh
5. Click **Run Validation**
6. Review results; fix issues in DCC and reimport
7. (Optional) **Export JSON Report** for CI integration

## Customizing Rules

Edit `Config/ValidationRules.json`:

```json
{
  "naming_prefix": "SK_",
  "min_lod_count": 3,
  "max_vertices_per_lod": [65000, 32000, 16000],
  "max_material_slots": 4,
  "skeleton_template": {
    "root": "",
    "pelvis": "root",
    "spine_01": "pelvis"
  }
}
```

No recompile needed — config reloads when the panel opens.

## Extending

Add a new rule by implementing `IValidationRule`:

```cpp
class FMyCustomRule : public IValidationRule
{
public:
    FString GetRuleName() const override { return TEXT("My Rule"); }
    FString GetDescription() const override { return TEXT("Checks something"); }
    TArray<FValidationResult> Validate(USkeletalMesh* Mesh) const override
    {
        // Your logic here
    }
};
```

Register it in `FCharacterValidator::BuildRules()`.

## CI Integration

The JSON report output can be consumed by build systems:

```json
{
  "errors": 2,
  "warnings": 1,
  "total_checks": 8,
  "results": [
    { "rule": "Skeleton Hierarchy", "severity": "error", "message": "Missing required bone: hand_l", "fix": "Add bone to skeleton" }
  ]
}
```

Gate merges on `errors == 0` in your CI pipeline.

## Requirements

- Unreal Engine 5.4+
- Editor module only (does not ship with game builds)

## Author

**Mark Gross** — Technical Artist (Characters / Rigging / Games)
- Portfolio: [cmptr.co](https://cmptr.co)
- GitHub: [github.com/muddwallprod14](https://github.com/muddwallprod14)
