#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>

namespace SageTestMallServer {

struct SageTestServedRequests
{
    int m_connectionCount = 0;
    QElapsedTimer m_sinceFirstResponse{};
    QList<QByteArray> m_requests{};
    QList<qint64> m_requestTimesMs{};
};

inline void serveResponses(QTcpServer& server, const QList<QByteArray>& responses, SageTestServedRequests& served)
{
    QTcpServer* listeningServer = &server;
    SageTestServedRequests* servedRequests = &served;
    QObject::connect(
        listeningServer, &QTcpServer::newConnection, listeningServer, [listeningServer, responses, servedRequests]() {
            QTcpSocket* socket = listeningServer->nextPendingConnection();
            const QByteArray response = responses.value(servedRequests->m_connectionCount, responses.constLast());
            ++servedRequests->m_connectionCount;
            QObject::connect(socket, &QTcpSocket::readyRead, socket,
                             [socket, response, servedRequests, request = QByteArray(), isAnswered = false]() mutable {
                                 request.append(socket->readAll());
                                 if (isAnswered || !request.contains("\r\n\r\n")) {
                                     return;
                                 }
                                 isAnswered = true;
                                 servedRequests->m_requests.append(request);
                                 if (!servedRequests->m_sinceFirstResponse.isValid()) {
                                     servedRequests->m_sinceFirstResponse.start();
                                 }
                                 servedRequests->m_requestTimesMs.append(
                                     servedRequests->m_sinceFirstResponse.elapsed());
                                 socket->write(response);
                                 socket->disconnectFromHost();
                             });
        });
}

inline QByteArray httpResponse(const QByteArray& statusLine, const QByteArray& body)
{
    return QByteArray("HTTP/1.1 ") + statusLine +
           "\r\nContent-Type: application/json\r\nContent-Length: " + QByteArray::number(body.size()) +
           "\r\nConnection: close\r\n\r\n" + body;
}

inline QByteArray okResponse(const QByteArray& body)
{
    return httpResponse(QByteArray("200 OK"), body);
}

inline QString localHost(const QTcpServer& server)
{
    return QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort());
}

}
