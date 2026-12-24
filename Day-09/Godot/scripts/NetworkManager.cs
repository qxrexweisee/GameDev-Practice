
using Godot;
using System;

public partial class NetworkManager : Node
{
	public const int Port = 7777;
	public const int MaxClients = 2;

	public event Action? ConnectionSucceeded;
	public event Action? ConnectionFailed;
	public event Action<long>? PlayerConnected;
	public event Action<long>? PlayerDisconnected;

	public bool IsConnected => Multiplayer.MultiplayerPeer != null
		&& Multiplayer.MultiplayerPeer.GetConnectionStatus()
			== MultiplayerPeer.ConnectionStatus.Connected;

	public override void _Ready()
	{
		Multiplayer.ConnectedToServer += OnConnectedToServer;
		Multiplayer.ConnectionFailed += OnConnectionFailed;
		Multiplayer.ServerDisconnected += OnServerDisconnected;
		Multiplayer.PeerConnected += OnPeerConnected;
		Multiplayer.PeerDisconnected += OnPeerDisconnected;

		GD.Print("NETWORK MANAGER INITIALIZED");
	}

	public Error CreateServer()
	{
		var peer = new ENetMultiplayerPeer();

		Error error = peer.CreateServer(Port, MaxClients);

		if (error != Error.Ok)
		{
			GD.PrintErr("SERVER CREATION FAILED: ", error);
			return error;
		}

		Multiplayer.MultiplayerPeer = peer;

		GD.Print("SERVER CREATED");
		GD.Print("PORT: ", Port);
		GD.Print("SERVER ID: ", Multiplayer.GetUniqueId());

		return Error.Ok;
	}

	public Error JoinServer(string address)
	{
		var peer = new ENetMultiplayerPeer();

		Error error = peer.CreateClient(address, Port);

		if (error != Error.Ok)
		{
			GD.PrintErr("CLIENT CONNECTION FAILED: ", error);
			return error;
		}

		Multiplayer.MultiplayerPeer = peer;

		GD.Print("CONNECTING TO SERVER: ", address);

		return Error.Ok;
	}

	public void DisconnectFromServer()
	{
		if (Multiplayer.MultiplayerPeer != null)
		{
			Multiplayer.MultiplayerPeer.Close();
			Multiplayer.MultiplayerPeer = null;
		}

		GD.Print("DISCONNECTED FROM SERVER");
	}

	private void OnConnectedToServer()
	{
		GD.Print("CONNECTED TO SERVER");
		GD.Print("MY PEER ID: ", Multiplayer.GetUniqueId());

		ConnectionSucceeded?.Invoke();
	}

	private void OnConnectionFailed()
	{
		GD.PrintErr("CONNECTION FAILED");

		Multiplayer.MultiplayerPeer = null;

		ConnectionFailed?.Invoke();
	}

	private void OnServerDisconnected()
	{
		GD.Print("SERVER DISCONNECTED");

		Multiplayer.MultiplayerPeer = null;
	}

	private void OnPeerConnected(long id)
	{
		GD.Print("PLAYER CONNECTED: ", id);

		PlayerConnected?.Invoke(id);
	}

	private void OnPeerDisconnected(long id)
	{
		GD.Print("PLAYER DISCONNECTED: ", id);

		PlayerDisconnected?.Invoke(id);
	}

	public override void _ExitTree()
	{
		Multiplayer.ConnectedToServer -= OnConnectedToServer;
		Multiplayer.ConnectionFailed -= OnConnectionFailed;
		Multiplayer.ServerDisconnected -= OnServerDisconnected;
		Multiplayer.PeerConnected -= OnPeerConnected;
		Multiplayer.PeerDisconnected -= OnPeerDisconnected;
	}
}
