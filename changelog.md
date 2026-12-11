# Unreleased
- Renamed the mod to **Magical** (id `magicalstudio1.magical`).
- Fixed: the popup read the `default-density` setting, which was not declared in `mod.json`; it is now declared (default 50%).
- Fixed: the `default-theme` setting was declared but ignored; the popup now opens on that theme.
- Fixed: undefined behaviour in the placement hash for large editor coordinates. Existing layouts may place decorations at slightly different spots.

# v1.0.0
- Initial release with 8 decoration themes, color swatches, layout preview, and multi-platform GitHub Actions CI.
