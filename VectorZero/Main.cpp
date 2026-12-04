#include "pch.h"

#include "Client.h"

// VectorZero.exe runs the client and, from stage 1 on, the server in one process (ADR-001). Until
// there is a server to start, this is the client alone.
int WINAPI wWinMain(_In_ HINSTANCE _instance, _In_opt_ HINSTANCE /*_previousInstance*/, _In_ LPWSTR /*_commandLine*/, _In_ int _showCommand)
{
  GameApp::Client client;
  return client.Run(_instance, _showCommand);
}
