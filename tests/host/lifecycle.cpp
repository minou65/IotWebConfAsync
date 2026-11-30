#include <cassert>
#include <iostream>
#include "IotWebConfAsync.h"

FakeSerial Serial;

class TestConfiguration : public AsyncIotWebConf {
public:
    TestConfiguration(DNSServer* dns, AsyncWebServerWrapper* server)
        : AsyncIotWebConf("device", dns, server, "password") {}
    bool busy() const { return _webRequestWrapper != nullptr; }
};

int main() {
    DNSServer dns;
    AsyncWebServer server;
    AsyncWebServerWrapper serverWrapper(&server);
    TestConfiguration config(&dns, &serverWrapper);

    {
        AsyncWebServerRequest request;
        bool disconnected = false;
        request.onDisconnect([&disconnected]() { disconnected = true; });
        { AsyncWebRequestWrapper wrapper(&request); }
        request.disconnect();
        assert(disconnected);
    }
    {
        AsyncWebServerRequest request;
        AsyncWebRequestWrapper wrapper(&request);
        wrapper.setConfiguration(&config);
        wrapper.setContentLength(static_cast<size_t>(-1));
        wrapper.send(200, "text/html", "");
        assert(request.response()->code == 500);
        assert(!config.busy());
    }

    config.state = iotwebconf::OnLine;
    {
        AsyncWebServerRequest request;
        request.authenticated = false;
        config.handleConfig(&request);
        assert(request.response()->code == 401);
        assert(!config.busy());
    }
    config.state = iotwebconf::Offline;
    {
        AsyncWebServerRequest request;
        request.save = true;
        config.handleConfig(&request);
        assert(request.response()->code == 200);
        assert(!config.busy());
    }
    {
        AsyncWebServerRequest request;
        request.save = true;
        config.valid = false;
        config.handleConfig(&request);
        assert(request.response()->code == 200);
        assert(config.busy());
        request.disconnect();
        assert(!config.busy());
        config.valid = true;
    }
    {
        AsyncWebServerRequest first;
        config.handleConfig(&first);
        assert(first.response()->code == 200);
        assert(config.busy());
        uint8_t buffer[8];
        assert(first.response()->read(buffer, sizeof(buffer)) > 0);

        AsyncWebServerRequest second;
        config.handleConfig(&second);
        assert(second.response()->code == 503);
        assert(first.response()->read(buffer, sizeof(buffer)) > 0);
        first.disconnect();
        assert(!config.busy());

        AsyncWebServerRequest retry;
        config.handleConfig(&retry);
        assert(retry.response()->code == 200);
        assert(config.busy());
        size_t bytes = 0;
        size_t count;
        while ((count = retry.response()->read(buffer, sizeof(buffer))) != 0) bytes += count;
        assert(bytes > 0);
        retry.disconnect();
        assert(!config.busy());
    }
    for (int i = 0; i < 100; ++i) {
        AsyncWebServerRequest request;
        config.handleConfig(&request);
        assert(config.busy());
        request.disconnect();
        assert(!config.busy());
    }
    std::cout << "Lifecycle tests passed\n";
}
