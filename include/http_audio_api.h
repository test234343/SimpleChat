// ============================================================================
// include/http_audio_api.h
// HTTP API для загрузки и скачивания аудио файлов
// ============================================================================

#pragma once

#include "audio_storage.h"
#include "chat_service.h"
#include <boost/asio.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <memory>
#include <string>
#include <map>

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;

/**
 * @brief HTTP сессия для обработки API запросов
 */
class HttpApiSession : public std::enable_shared_from_this<HttpApiSession> {
public:
    HttpApiSession(tcp::socket&& socket, 
                   AudioStorage& audioStorage,
                   ChatService& chatService);

    void run();

private:
    void do_read();
    void on_read(beast::error_code ec, std::size_t bytes_transferred);
    void on_write(beast::error_code ec, std::size_t bytes_transferred, bool close);

    void handle_request();
    
    // API handlers
    void handle_upload();
    void handle_download(const std::string& fileId);
    
    // Response helpers
    void send_json_response(http::status status, const std::string& body);
    void send_error(http::status status, const std::string& message);
    void send_file(const std::string& path, const std::string& contentType);
    
    // Auth helpers
    bool validate_auth();
    std::string extract_token();
    
    // Multipart parsing
    bool parse_multipart(std::vector<uint8_t>& audioData, int& duration);
    std::string get_boundary();

    beast::tcp_stream stream_;
    beast::flat_buffer buffer_;
    http::request<http::string_body> request_;
    std::shared_ptr<void> response_;
    
    AudioStorage& audioStorage_;
    ChatService& chatService_;
};

/**
 * @brief HTTP Listener для API запросов (отдельный порт)
 */
class HttpApiListener : public std::enable_shared_from_this<HttpApiListener> {
public:
    HttpApiListener(net::io_context& ioc, 
                    tcp::endpoint endpoint,
                    AudioStorage& audioStorage,
                    ChatService& chatService);

    void run();

private:
    void do_accept();
    void on_accept(beast::error_code ec, tcp::socket socket);

    net::io_context& ioc_;
    tcp::acceptor acceptor_;
    AudioStorage& audioStorage_;
    ChatService& chatService_;
};
