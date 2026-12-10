// Downloads quotes, news and weather in a background task.
#pragma once
#include <WString.h>

namespace fetch {
void begin();
// Call from the UI thread: applies what arrived and asks for what is due.
// data is false during setup, when only city searches run.
void loop(bool online, bool data);
// What is still missing before the screens are complete: 0 weather, 1 quotes or
// news, 2 nothing.
int loaded();
// City and asset search for the phone page, which has no internet while setting
// up. False while the answer for this query is still on its way.
bool search(bool assets, const char *query, String &json);
} // namespace fetch
