#pragma once
// Read-only HTTP server, loopback only. Each instance serves one project.
typedef struct HDServer HDServer;
HDServer *HDStart(const char *root, const char *only_file, unsigned short port);
void HDStop(HDServer *server);
