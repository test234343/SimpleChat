// ============================================================================
// src/http_audio_api.cpp
// Реализация HTTP API для аудио файлов
// ============================================================================

#include "http_audio_api.h"
#include "types.h"
#include <nlohmann/json.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <regex>

using json = nlohmann::json;

// ============================================================================
// HttpApiSession
// ============================================================================

HttpApiSession::HttpApiSession(tcp::socket&& socket,
                               AudioStorage& audioStorage,
                               ChatService& chatService)
    : stream_(std::move(socket))
    , audioStorage_(audioStorage)
    , chatService_(chatService)
{
}

void HttpApiSession::run()
{
    net::dispatch(stream_.get_executor(),
        beast::bind_front_handler(&HttpApiSession::do_read, shared_from_this()));
}

void HttpApiSession::do_read()
{
    request_ = {};
    
    // Set timeout
    stream_.expires_after(std::chrono::seconds(30));

    http::async_read(stream_, buffer_, request_,
        beast::bind_front_handler(&HttpApiSession::on_read, shared_from_this()));
}

void HttpApiSession::on_read(beast::error_code ec, std::size_t bytes_transferred)
{
    boost::ignore_unused(bytes_transferred);

    if (ec == http::error::end_of_stream) {
        stream_.socket().shutdown(tcp::socket::shutdown_send, ec);
        return;
    }

    if (ec) {
        std::cerr << "[HttpApi] Read error: " << ec.message() << std::endl;
        return;
    }

    handle_request();
}

void HttpApiSession::on_write(beast::error_code ec, std::size_t bytes_transferred, bool close)
{
    boost::ignore_unused(bytes_transferred);

    if (ec) {
        std::cerr << "[HttpApi] Write error: " << ec.message() << std::endl;
        return;
    }

    if (close) {
        stream_.socket().shutdown(tcp::socket::shutdown_send, ec);
        return;
    }

    response_ = nullptr;
    do_read();
}


void HttpApiSession::handle_request()
{
    std::string target = std::string(request_.target());
    std::cout << "[HttpApi] " << request_.method_string() << " " << target << std::endl;

    // CORS preflight
    if (request_.method() == http::verb::options) {
        auto res = std::make_shared<http::response<http::empty_body>>(http::status::no_content, request_.version());
        res->set(http::field::server, "SimpleChat Audio API");
        res->set(http::field::access_control_allow_origin, "*");
        res->set(http::field::access_control_allow_methods, "GET, POST, OPTIONS");
        res->set(http::field::access_control_allow_headers, "Authorization, Content-Type");
        res->keep_alive(request_.keep_alive());
        res->prepare_payload();
        
        response_ = res;
        auto self = shared_from_this();
        http::async_write(stream_, *res,
            [self, res](beast::error_code ec, std::size_t bytes) {
                self->on_write(ec, bytes, false);
            });
        return;
    }

    // Route: POST /api/audio/upload
    if (request_.method() == http::verb::post && target == "/api/audio/upload") {
        handle_upload();
        return;
    }

    // Route: GET /api/audio/{fileId}
    std::regex downloadRegex(R"(/api/audio/([a-f0-9\-]+))");
    std::smatch match;
    if (request_.method() == http::verb::get && std::regex_match(target, match, downloadRegex)) {
        handle_download(match[1].str());
        return;
    }

    // 404 Not Found
    send_error(http::status::not_found, "Not Found");
}

void HttpApiSession::handle_upload()
{
    // Validate auth (simplified - in production use proper JWT)
    if (!validate_auth()) {
        send_error(http::status::unauthorized, "Unauthorized");
        return;
    }

    // Parse multipart data
    std::vector<uint8_t> audioData;
    int duration = 0;
    
    if (!parse_multipart(audioData, duration)) {
        send_error(http::status::bad_request, "Invalid multipart data");
        return;
    }

    // Validate size
    if (!AudioStorage::isValidSize(audioData.size())) {
        send_error(http::status::payload_too_large, "File too large (max 10MB)");
        return;
    }

    // Validate format
    if (!AudioStorage::isValidFormat(audioData)) {
        send_error(http::status::bad_request, "Invalid audio format (WAV required)");
        return;
    }

    // Store audio
    std::string fileId = audioStorage_.storeAudio(audioData, AudioStorage::MIME_WAV);
    if (fileId.empty()) {
        send_error(http::status::internal_server_error, "Failed to store audio");
        return;
    }

    // Success response
    json response = {
        {"status", "success"},
        {"fileId", fileId},
        {"url", "/api/audio/" + fileId},
        {"duration", duration},
        {"size", audioData.size()}
    };

    send_json_response(http::status::ok, response.dump());
    std::cout << "[HttpApi] Uploaded audio: " << fileId << " (" << audioData.size() << " bytes)" << std::endl;
}

void HttpApiSession::handle_download(const std::string& fileId)
{
    // Validate auth
    if (!validate_auth()) {
        send_error(http::status::unauthorized, "Unauthorized");
        return;
    }

    // Get file path
    auto pathOpt = audioStorage_.getFilePath(fileId);
    if (!pathOpt) {
        send_error(http::status::not_found, "Audio not found");
        return;
    }

    // Send file
    send_file(*pathOpt, "audio/wav");
    std::cout << "[HttpApi] Downloaded audio: " << fileId << std::endl;
}

void HttpApiSession::send_json_response(http::status status, const std::string& body)
{
    auto res = std::make_shared<http::response<http::string_body>>(status, request_.version());
    res->set(http::field::server, "SimpleChat Audio API");
    res->set(http::field::content_type, "application/json");
    res->set(http::field::access_control_allow_origin, "*");
    res->keep_alive(request_.keep_alive());
    res->body() = body;
    res->prepare_payload();

    response_ = res;
    bool needEof = res->need_eof();
    auto self = shared_from_this();
    http::async_write(stream_, *res,
        [self, res, needEof](beast::error_code ec, std::size_t bytes) {
            self->on_write(ec, bytes, needEof);
        });
}

void HttpApiSession::send_error(http::status status, const std::string& message)
{
    json error = {
        {"status", "error"},
        {"message", message}
    };
    send_json_response(status, error.dump());
}

void HttpApiSession::send_file(const std::string& path, const std::string& contentType)
{
    beast::error_code ec;
    http::file_body::value_type body;
    body.open(path.c_str(), beast::file_mode::scan, ec);

    if (ec) {
        send_error(http::status::internal_server_error, "Failed to open file");
        return;
    }

    auto const size = body.size();

    // Check for Range header
    auto rangeHeader = request_.find(http::field::range);
    if (rangeHeader != request_.end()) {
        // Parse Range: bytes=start-end
        std::string rangeStr = std::string(rangeHeader->value());
        std::regex rangeRegex(R"(bytes=(\d+)-(\d*))");
        std::smatch match;
        
        if (std::regex_match(rangeStr, match, rangeRegex)) {
            size_t start = std::stoull(match[1].str());
            size_t end = match[2].str().empty() ? size - 1 : std::stoull(match[2].str());
            
            if (start < size && end < size && start <= end) {
                // Partial content response
                auto res = std::make_shared<http::response<http::file_body>>(
                    std::piecewise_construct,
                    std::make_tuple(std::move(body)),
                    std::make_tuple(http::status::partial_content, request_.version()));
                
                res->set(http::field::server, "SimpleChat Audio API");
                res->set(http::field::content_type, contentType);
                res->set(http::field::access_control_allow_origin, "*");
                res->set(http::field::accept_ranges, "bytes");
                res->set(http::field::content_range, 
                    "bytes " + std::to_string(start) + "-" + std::to_string(end) + "/" + std::to_string(size));
                res->set(http::field::cache_control, "public, max-age=86400");
                res->content_length(end - start + 1);
                res->keep_alive(request_.keep_alive());

                response_ = res;
                bool needEof = res->need_eof();
                auto self = shared_from_this();
                http::async_write(stream_, *res,
                    [self, res, needEof](beast::error_code ec, std::size_t bytes) {
                        self->on_write(ec, bytes, needEof);
                    });
                return;
            }
        }
    }

    // Full file response
    auto res = std::make_shared<http::response<http::file_body>>(
        std::piecewise_construct,
        std::make_tuple(std::move(body)),
        std::make_tuple(http::status::ok, request_.version()));
    
    res->set(http::field::server, "SimpleChat Audio API");
    res->set(http::field::content_type, contentType);
    res->set(http::field::access_control_allow_origin, "*");
    res->set(http::field::accept_ranges, "bytes");
    res->set(http::field::cache_control, "public, max-age=86400");
    res->content_length(size);
    res->keep_alive(request_.keep_alive());

    response_ = res;
    bool needEof = res->need_eof();
    auto self = shared_from_this();
    http::async_write(stream_, *res,
        [self, res, needEof](beast::error_code ec, std::size_t bytes) {
            self->on_write(ec, bytes, needEof);
        });
}

bool HttpApiSession::validate_auth()
{
    std::string token = extract_token();
    if (token.empty()) {
        return false;
    }
    
    // Simplified auth - in production, validate JWT token properly
    // For now, accept any non-empty token
    return !token.empty();
}

std::string HttpApiSession::extract_token()
{
    auto authHeader = request_.find(http::field::authorization);
    if (authHeader == request_.end()) {
        return "";
    }

    std::string auth = std::string(authHeader->value());
    if (auth.substr(0, 7) == "Bearer ") {
        return auth.substr(7);
    }
    return "";
}

bool HttpApiSession::parse_multipart(std::vector<uint8_t>& audioData, int& duration)
{
    std::string contentType = std::string(request_[http::field::content_type]);
    
    // Get boundary
    std::string boundary = get_boundary();
    if (boundary.empty()) {
        std::cerr << "[HttpApi] No boundary in Content-Type" << std::endl;
        return false;
    }

    std::string body = request_.body();
    std::string delimiter = "--" + boundary;
    std::string endDelimiter = delimiter + "--";

    // Find audio file part
    size_t pos = 0;
    while ((pos = body.find(delimiter, pos)) != std::string::npos) {
        pos += delimiter.length();
        if (body.substr(pos, 2) == "--") break; // End delimiter
        
        // Skip CRLF
        if (body[pos] == '\r') pos++;
        if (body[pos] == '\n') pos++;

        // Parse headers
        size_t headerEnd = body.find("\r\n\r\n", pos);
        if (headerEnd == std::string::npos) continue;
        
        std::string headers = body.substr(pos, headerEnd - pos);
        pos = headerEnd + 4;

        // Find next boundary
        size_t nextBoundary = body.find(delimiter, pos);
        if (nextBoundary == std::string::npos) continue;
        
        // Content is between pos and nextBoundary - 2 (for CRLF before boundary)
        size_t contentEnd = nextBoundary - 2;
        if (contentEnd <= pos) continue;

        // Check if this is the file part
        if (headers.find("name=\"file\"") != std::string::npos ||
            headers.find("name=\"audio\"") != std::string::npos ||
            headers.find("filename=") != std::string::npos) {
            
            std::string content = body.substr(pos, contentEnd - pos);
            audioData.assign(content.begin(), content.end());
        }
        // Check if this is duration
        else if (headers.find("name=\"duration\"") != std::string::npos) {
            std::string content = body.substr(pos, contentEnd - pos);
            try {
                duration = std::stoi(content);
            } catch (...) {
                duration = 0;
            }
        }

        pos = nextBoundary;
    }

    return !audioData.empty();
}

std::string HttpApiSession::get_boundary()
{
    std::string contentType = std::string(request_[http::field::content_type]);
    
    std::regex boundaryRegex(R"(boundary=([^\s;]+))");
    std::smatch match;
    
    if (std::regex_search(contentType, match, boundaryRegex)) {
        std::string boundary = match[1].str();
        // Remove quotes if present
        if (boundary.front() == '"' && boundary.back() == '"') {
            boundary = boundary.substr(1, boundary.length() - 2);
        }
        return boundary;
    }
    
    return "";
}

// ============================================================================
// HttpApiListener
// ============================================================================

HttpApiListener::HttpApiListener(net::io_context& ioc,
                                 tcp::endpoint endpoint,
                                 AudioStorage& audioStorage,
                                 ChatService& chatService)
    : ioc_(ioc)
    , acceptor_(ioc)
    , audioStorage_(audioStorage)
    , chatService_(chatService)
{
    beast::error_code ec;

    acceptor_.open(endpoint.protocol(), ec);
    if (ec) {
        std::cerr << "[HttpApi] Open error: " << ec.message() << std::endl;
        return;
    }

    acceptor_.set_option(net::socket_base::reuse_address(true), ec);
    if (ec) {
        std::cerr << "[HttpApi] Set option error: " << ec.message() << std::endl;
        return;
    }

    acceptor_.bind(endpoint, ec);
    if (ec) {
        std::cerr << "[HttpApi] Bind error: " << ec.message() << std::endl;
        return;
    }

    acceptor_.listen(net::socket_base::max_listen_connections, ec);
    if (ec) {
        std::cerr << "[HttpApi] Listen error: " << ec.message() << std::endl;
        return;
    }

    std::cout << "[HttpApi] Audio API listening on port " << endpoint.port() << std::endl;
}

void HttpApiListener::run()
{
    do_accept();
}

void HttpApiListener::do_accept()
{
    acceptor_.async_accept(
        net::make_strand(ioc_),
        beast::bind_front_handler(&HttpApiListener::on_accept, shared_from_this()));
}

void HttpApiListener::on_accept(beast::error_code ec, tcp::socket socket)
{
    if (ec) {
        std::cerr << "[HttpApi] Accept error: " << ec.message() << std::endl;
    } else {
        std::make_shared<HttpApiSession>(
            std::move(socket), audioStorage_, chatService_)->run();
    }
    do_accept();
}
