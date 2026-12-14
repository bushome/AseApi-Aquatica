# The bundled logging library (spdlog 0.16.2 / fmt 4.1.0)

**Category:** known limitation

The API bundles spdlog 0.16.2 and fmt 4.1.0, both from 2017, in `Core/Public/Logger`. They can't be updated in this repository on their own: the API hands its spdlog log sinks to every plugin's logger (`GetLogSinks()`), so the spdlog version is part of the interface between the API and plugins. A plugin built against different spdlog headers than the API it runs on would break. Updating means a new API version and every plugin rebuilt against the new headers at the same time, including closed-source plugins.

The measured cost of logging was the console write, which this API already moves off the game thread without a rebuild: see [Console log lines written on a background thread](async-console-log.md).

The bundled versions stay as they are in this repository.
