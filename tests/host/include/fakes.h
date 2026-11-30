#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#define F(value) value
#define IOTWEBCONF_ADMIN_USER_NAME "admin"
#define IOTWEBCONF_DEBUG_LINE(value) ((void)0)

class String {
public:
    String(const char* value = "") : value_(value ? value : "") {}
    size_t length() const { return value_.length(); }
    const char* c_str() const { return value_.c_str(); }
    operator const char*() const { return value_.c_str(); }
    String& operator+=(const char* value) { value_ += value; return *this; }
    void concat(const char* data, size_t size) { value_.append(data, size); }
    void replace(const char* from, const String& to) {
        const auto pos = value_.find(from);
        if (pos != std::string::npos) value_.replace(pos, std::strlen(from), to.value_);
    }
    friend String operator+(const String& left, const String& right) {
        String result;
        result.value_ = left.value_ + right.value_;
        return result;
    }
private:
    std::string value_;
};

struct FakeSerial {
    template<typename T> void print(const T&) {}
    template<typename T> void println(const T&) {}
    template<typename... T> void printf(const char*, T...) {}
};
extern FakeSerial Serial;
inline void yield() {}
template<typename T> T max(T a, T b) { return std::max(a, b); }
using HtmlChunkCallback = std::function<size_t(const char*, size_t)>;

struct IPAddress {};
class DNSServer {};
class AsyncClient {
public:
    IPAddress localIP() { return {}; }
    uint16_t localPort() { return 80; }
};

class AsyncWebServerResponse {
public:
    virtual ~AsyncWebServerResponse() = default;
    virtual size_t read(uint8_t*, size_t) { return 0; }
    void addHeader(const String&, const String&) {}
    void setCode(int value) { code = value; }
    int code = 200;
};
class AsyncResponseStream : public AsyncWebServerResponse {
public:
    void setContentLength(size_t) {}
    void print(const String&) {}
};
class AsyncChunkedResponse : public AsyncWebServerResponse {
public:
    using Filler = std::function<size_t(uint8_t*, size_t, size_t)>;
    AsyncChunkedResponse(const char*, Filler filler) : filler_(std::move(filler)) {}
    size_t read(uint8_t* buffer, size_t length) override { return filler_(buffer, length, 0); }
private:
    Filler filler_;
};
class AsyncWebServerRequest {
public:
    AsyncResponseStream* beginResponseStream(const char*) { return new AsyncResponseStream; }
    void send(AsyncWebServerResponse* response) { response_.reset(response); }
    void send(int code, const char*, const char*) {
        response_.reset(new AsyncWebServerResponse);
        response_->setCode(code);
    }
    void requestAuthentication() { send(401, "", ""); }
    bool authenticate(const char*, const char*) { return authenticated; }
    bool hasArg(const char*) { return save; }
    String arg(const String&) { return ""; }
    String host() const { return ""; }
    String url() const { return ""; }
    AsyncClient* client() { return &client_; }
    void onDisconnect(std::function<void()> callback) { disconnect_ = std::move(callback); }
    void disconnect() {
        if (disconnect_) disconnect_();
        response_.reset();
    }
    AsyncWebServerResponse* response() { return response_.get(); }
    bool authenticated = true;
    bool save = false;
private:
    AsyncClient client_;
    std::unique_ptr<AsyncWebServerResponse> response_;
    std::function<void()> disconnect_;
};
class AsyncWebServer {
public:
    void begin() {}
};
namespace asyncsrv { const char* const T_Cache_Control = "Cache-Control"; }

namespace iotwebconf {
enum State { OnLine, Offline };
class WebRequestWrapper {
public:
    virtual ~WebRequestWrapper() = default;
    virtual void send(int, const char*, const String&) = 0;
    virtual void sendHeader(const String&, const String&, bool) = 0;
    virtual void sendContent(const String&) = 0;
    virtual void setContentLength(size_t) = 0;
    virtual void stop() = 0;
    virtual const String hostHeader() const = 0;
    virtual IPAddress localIP() = 0;
    virtual uint16_t localPort() = 0;
    virtual const String uri() const = 0;
    virtual bool authenticate(const char*, const char*) = 0;
    virtual void requestAuthentication() = 0;
    virtual bool hasArg(const String&) = 0;
    virtual String arg(const String) = 0;
};
class WebServerWrapper {
public:
    virtual ~WebServerWrapper() = default;
    virtual void handleClient() = 0;
    virtual void begin() = 0;
};
class OptionalGroupHtmlFormatProvider {
protected:
    virtual String getStyleInner() { return ""; }
};
class HtmlFormatProvider {
public:
    String getHead() { return "head"; }
    String getScript() { return "script"; }
    String getStyle() { return "style"; }
    String getHeadExtension() { return ""; }
    String getHeadEnd() { return ""; }
    String getFormStart() { return "form"; }
    String getFormEnd() { return ""; }
    String getEnd() { return "end"; }
};
class ParameterGroup {
public:
    bool renderHtml(bool, WebRequestWrapper*, const HtmlChunkCallback& writer) {
        writer("parameter", 9);
        return true;
    }
};
class IotWebConf {
public:
    IotWebConf(const char*, DNSServer*, WebServerWrapper*, const char*, const char*) {}
    State getState() const { return state; }
    const char* getApPassword() { return "password"; }
    bool validateForm(WebRequestWrapper*) { return valid; }
    void handleConfig(WebRequestWrapper* wrapper) { wrapper->send(200, "text/html", "saved"); }
    HtmlFormatProvider* getHtmlFormatProvider() { return &format_; }
    ParameterGroup* getSystemParameterGroup() { return &group_; }
    ParameterGroup* getCustomParameterGroup() { return &group_; }
    const char* getThingName() { return "device"; }
    String getUpdateLinkHtml() { return ""; }
    String getConfigVersionHtml() { return ""; }
    State state = Offline;
    bool valid = true;
private:
    HtmlFormatProvider format_;
    ParameterGroup group_;
};
}
