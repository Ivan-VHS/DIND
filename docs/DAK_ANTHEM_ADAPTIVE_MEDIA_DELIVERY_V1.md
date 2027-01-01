# DAK Anthem — Adaptive Media and Screen Delivery Contract v1

**Owner:** DIND owns creative media planning, screen/shot specifications, asset hand-off and delivery manifests. DAK Anthem owns the mobile display profile, viewport/safe-area data, orientation policy and compositor surface contract. This document does not claim a completed DAK compositor.

## Intended use

DIND projects may deliver storyboards, motion references, tutorial assets, wallpapers and other creative media to an Anthem application. The receiving application declares the target profile and presentation constraints; DIND packages the authored assets with provenance and responsive intent.

## Required target dimensions

A delivery target records:
- device class and exact profile ID when known;
- logical viewport, pixel dimensions, pixel density and refresh-rate range;
- orientation and foldable posture constraints;
- safe insets, cutouts and system-reserved gesture regions;
- color space, HDR capability and supported image/video formats;
- minimum/maximum text scale and reduced-motion requirements.

## Media delivery rules

Keep source assets immutable and use derived variants for target-specific crops or resolutions. Every derived output records its source hash, transform parameters, color profile and encoder/tool version. A fallback is explicit and visually reviewed; never stretch a phone-only composition to tablet dimensions as a silent universal fallback.

## Delivery stages

1. Author and identify source media.
2. Define responsive intent and the exact target profile or an unqualified preview viewport.
3. Generate bounded, deterministic variants.
4. Validate dimensions, color metadata, file integrity and accessibility alternatives.
5. Export a manifest with source/output hashes and preview evidence.
6. Let the receiving application choose a variant from actual OS-provided display capabilities.

DIND owns the creative delivery plan, not the OS display driver, compositor or device compatibility registry.
