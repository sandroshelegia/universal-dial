# Universal Dial

Keep the repository generic. Never include real household profiles, network credentials, local paths, device identifiers or exported settings in source, demos, tests, screenshots or release files. Use fictional fixtures. Discover capabilities from Home Assistant and store choices in per-device profiles.

Maintain a single shared user interface. Board adapters describe physical hardware and capabilities. Check interactions and rendering across supported screen sizes. Keep the dashboard file in dist synchronized with home-assistant. Build public images only with tools/public_build.py. Never publish a private device build.
