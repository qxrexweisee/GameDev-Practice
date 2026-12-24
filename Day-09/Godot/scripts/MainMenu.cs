
using Godot;

public partial class MainMenu : Control
{
	private NetworkManager _network;

	private LineEdit _ipInput;
	private Label _statusLabel;

	public override void _Ready()
	{
		_network = GetNode<NetworkManager>(
            "/root/NetworkManager"
		);

		GetNode<Button>("MenuButtons/StartGame")
			.Pressed += StartGame;

		GetNode<Button>("MenuButtons/Settings")
			.Pressed += OpenSettings;

		GetNode<Button>("MenuButtons/Exit")
			.Pressed += ExitGame;

		CreateMultiplayerButtons();

		_network.ConnectionSucceeded += OnConnectionSucceeded;
		_network.ConnectionFailed += OnConnectionFailed;
	}

	private void CreateMultiplayerButtons()
	{
		var menu = GetNode<VBoxContainer>("MenuButtons");

		var hostButton = new Button
		{
			Text = "HOST GAME"
		};

		hostButton.Pressed += HostGame;
		menu.AddChild(hostButton);

		_ipInput = new LineEdit
		{
			PlaceholderText = "Server IP (127.0.0.1)",
			Text = "127.0.0.1"
		};

		menu.AddChild(_ipInput);

		var joinButton = new Button
		{
			Text = "JOIN GAME"
		};

		joinButton.Pressed += JoinGame;
		menu.AddChild(joinButton);

		_statusLabel = new Label
		{
			Text = "Offline"
		};

		menu.AddChild(_statusLabel);
	}

	private void HostGame()
	{
		Error error = _network.CreateServer();

		if (error != Error.Ok)
		{
			_statusLabel.Text = "SERVER ERROR: " + error;
			return;
		}

		_statusLabel.Text = "Server started!";

		OpenWorld();
	}

	private void JoinGame()
	{
		string address = _ipInput.Text.Trim();

		if (string.IsNullOrWhiteSpace(address))
		{
			_statusLabel.Text = "Enter server IP!";
			return;
		}

		Error error = _network.JoinServer(address);

		if (error != Error.Ok)
		{
			_statusLabel.Text = "CONNECTION ERROR: " + error;
			return;
		}

		_statusLabel.Text = "Connecting...";
	}

	private void OnConnectionSucceeded()
	{
		CallDeferred(nameof(OpenWorld));
	}

	private void OnConnectionFailed()
	{
		_statusLabel.Text = "Connection failed!";
	}

	private void OpenWorld()
	{
		GetTree().ChangeSceneToFile(
            "res://scenes/world.tscn"
		);
	}

	private void StartGame()
	{
		GetTree().ChangeSceneToFile(
            "res://scenes/world.tscn"
		);
	}

	private void OpenSettings()
	{
		GD.Print("Настройки");
	}

	private void ExitGame()
	{
		GetTree().Quit();
	}

	public override void _ExitTree()
	{
		if (_network != null)
		{
			_network.ConnectionSucceeded -= OnConnectionSucceeded;
			_network.ConnectionFailed -= OnConnectionFailed;
		}
	}
}
