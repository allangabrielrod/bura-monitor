// Downloads quotes, news and weather in a background task.
#pragma once

namespace fetch {
void begin();
// Call from the UI thread: applies what arrived and asks for what is due.
void loop(bool online);
} // namespace fetch
