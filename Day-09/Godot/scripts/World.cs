using Godot;

public partial class World : Node2D
{
	private const string PlayerScenePath = "res://scenes/player.tscn";
	private const int ServerPeerId = 1;

	private NetworkManager _networkManager;
	private PackedScene _playerScene;

	public override void _Ready()
	{
		_playerScene = GD.Load<PackedScene>(PlayerScenePath);

		if (_playerScene == null)
		{
			GD.PushError($"Не удалось загрузить сцену игрока: {PlayerScenePath}");
			return;
		}

		_networkManager = GetNodeOrNull<NetworkManager>("/root/NetworkManager");

		if (Multiplayer.HasMultiplayerPeer() && !Multiplayer.IsServer())
		{
			// Клиент сообщает серверу, что его World и MultiplayerSpawner уже готовы.
			RpcId(ServerPeerId, nameof(RequestPlayerSpawn));
			GD.Print("WORLD READY: spawn request sent to server");
			return;
		}

		// Host или одиночный режим: создаём локального игрока.
		SpawnPlayer(Multiplayer.GetUniqueId());

		if (_networkManager != null)
			_networkManager.PlayerDisconnected += OnPlayerDisconnected;
	}

	[Rpc(
		MultiplayerApi.RpcMode.AnyPeer,
		CallLocal = false,
		TransferMode = MultiplayerPeer.TransferModeEnum.Reliable
	)]
	public void RequestPlayerSpawn()
	{
		if (!Multiplayer.IsServer())
			return;

		long peerId = Multiplayer.GetRemoteSenderId();

		if (peerId <= 0)
			return;

		GD.Print($"PLAYER SPAWN REQUEST: {peerId}");
		SpawnPlayer(peerId);
	}

	private void SpawnPlayer(long peerId)
	{
		// Создавать и удалять сетевые узлы должен только сервер.
		if (Multiplayer.HasMultiplayerPeer() && !Multiplayer.IsServer())
			return;

		string playerName = $"Player_{peerId}";

		// Защита от повторного запроса на создание того же игрока.
		if (GetNodeOrNull<Node2D>(playerName) != null)
		{
			GD.Print($"PLAYER ALREADY EXISTS: {playerName}");
			return;
		}

		Node2D player = _playerScene.Instantiate<Node2D>();
		player.Name = playerName;

		// Назначаем владельца до добавления в дерево, чтобы authority был
		// корректным уже во время _EnterTree() и _Ready() скрипта Player.
		player.SetMultiplayerAuthority((int)peerId, true);

		// Сохраняем исходную позицию хоста и размещаем второго игрока рядом.
		player.Position = new Vector2(91 + (peerId - ServerPeerId) * 32, -8);

		AddChild(player);

		GD.Print(
			$"PLAYER SPAWNED: {playerName} | AUTHORITY: {player.GetMultiplayerAuthority()}"
		);
	}

	private void OnPlayerDisconnected(long peerId)
	{
		if (!Multiplayer.IsServer())
			return;

		Node player = GetNodeOrNull<Node>($"Player_{peerId}");

		if (player == null)
			return;

		GD.Print($"REMOVING DISCONNECTED PLAYER: Player_{peerId}");
		player.QueueFree();
	}

	public override void _ExitTree()
	{
		if (_networkManager != null)
			_networkManager.PlayerDisconnected -= OnPlayerDisconnected;
	}
}
