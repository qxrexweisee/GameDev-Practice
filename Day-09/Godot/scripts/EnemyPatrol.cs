
using Godot;

public partial class EnemyPatrol : PathFollow2D
{
	[Export] public float Speed { get; set; } = 50f;

	private int _direction = 1;

	public override void _Ready()
	{
		ConfigureReplication();
	}

	private void ConfigureReplication()
	{
		// Synchronizer exists locally on every peer.
		if (GetNodeOrNull<MultiplayerSynchronizer>(
			"EnemySynchronizer") != null)
			return;

		var synchronizer = new MultiplayerSynchronizer
		{
			Name = "EnemySynchronizer",
			RootPath = new NodePath("..")
		};

		synchronizer.SetMultiplayerAuthority(1, true);

		var config = new SceneReplicationConfig();

		NodePath progressPath = new NodePath(".:progress");

		config.AddProperty(progressPath);
		config.PropertySetSpawn(progressPath, true);
		config.PropertySetSync(progressPath, true);

		synchronizer.ReplicationConfig = config;

		AddChild(synchronizer);

		GD.Print("ENEMY REPLICATION CONFIGURED: ", Name);
	}

	public override void _Process(double delta)
	{
		// The server controls enemy movement.
		if (Multiplayer.HasMultiplayerPeer() &&
			!Multiplayer.IsServer())
			return;

		Progress += Speed * (float)delta * _direction;

		if (ProgressRatio >= 1.0f)
			_direction = -1;
		else if (ProgressRatio <= 0.0f)
			_direction = 1;
	}
}
