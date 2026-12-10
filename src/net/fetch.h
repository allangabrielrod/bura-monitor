// Downloads quotes, news and weather in a background task.
#pragma once

namespace fetch {
void begin();
// Call from the UI thread: applies what arrived and asks for what is due.
void loop(bool online);
// What is still missing before the screens are complete: 0 weather, 1 quotes or
// news, 2 nothing.
int loaded();
} // namespace fetch
