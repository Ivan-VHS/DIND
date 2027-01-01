# DAK appearance adapter — Ivan-VHS/DIND

Scope: native design studio, canvas framing and tool panels.

Three DAK theme token sets are supplied as a prepared opt-in adapter. The owning studio UI must import `theme.css` and set `data-dak-theme` on its presentation root. This is not a canvas engine, renderer or native window-system replacement.

Surfaces: studio.chrome, canvas.surface, tool.panels, inspector.

Guard: Does not change native runtime, input routing, document model or rendering engine behavior.

Run `node --test integrations/dak-appearance/adapter.test.mjs`. Canonical contract: https://github.com/Ivan-VHS/DAK/blob/main/distribution/dak-appearance-theme-contract.v1.json
