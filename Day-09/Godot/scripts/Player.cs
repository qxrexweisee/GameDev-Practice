
using Godot;
using System;

public partial class Player : CharacterBody2D
{
	[Export]
	public int MaxHealth { get; set; } = 100;

	private int _health;
	private int _shield = 0;
	private bool _networkMoving;
	private bool _networkFlipH;
	private bool _networkDead;
	private bool _deathHandled;

	public int Shield => _shield;
	public int Health => _health;
	public float Speed = 300f;

	public event Action<int, int> ShieldChanged;
	public event Action<int, int> HealthChanged;

	[Export]
	public int NetworkHealth
	{
		get => _health;
		set
		{
			if (_health == value)
				return;

			bool tookDamage = value < _health;

			_health = Mathf.Clamp(value, 0, MaxHealth);

			HealthChanged?.Invoke(_health, MaxHealth);

			if (tookDamage)
				PlayDamageEffects();
		}
	}

	[Export]
	public int NetworkShield
	{
		get => _shield;
		set
		{
			if (_shield == value)
				return;

			_shield = Mathf.Clamp(value, 0, 100);

			ShieldChanged?.Invoke(_shield, 100);
		}
	}

	[Export]
	public bool NetworkMoving
	{
		get => _networkMoving;
		set
		{
			if (_networkMoving == value)
				return;

			_networkMoving = value;
			ApplyAnimationState();
		}
	}

	[Export]
	public bool NetworkFlipH
	{
		get => _networkFlipH;
		set
		{
			if (_networkFlipH == value)
				return;

			_networkFlipH = value;
			ApplyAnimationState();
		}
	}

	[Export]
	public bool NetworkDead
	{
		get => _networkDead;
		set
		{
			if (_networkDead == value)
				return;

			_networkDead = value;

			if (_networkDead)
				HandleDeath();
		}
	}

	private AnimatedSprite2D _animatedSprite;
	private Camera2D _camera;
	private RayCast2D _enemyRay;
	private AudioStreamPlayer _hurtSound;

	private MultiplayerSynchronizer _synchronizer;
	private MultiplayerSynchronizer _healthSynchronizer;

	private Vector2 _worldCenter;
	private Vector2 _viewportSize;

	private const float Margin = 32f;

	public override void _EnterTree()
	{
		string playerName = Name.ToString();

		if (playerName.StartsWith("Player_"))
		{
			string idText = playerName.Substring("Player_".Length);

			if (long.TryParse(idText, out long ownerId))
			{
				SetMultiplayerAuthority((int)ownerId, true);

				GD.Print($"PLAYER AUTHORITY ASSIGNED: {ownerId}");
			}
		}
	}

	public override void _Ready()
	{
		_animatedSprite = GetNode<AnimatedSprite2D>("AnimatedSprite2D");
		_camera = GetNode<Camera2D>("Camera2D");
		_hurtSound = GetNode<AudioStreamPlayer>("HurtSound");
		_enemyRay = GetNode<RayCast2D>("EnemyRay");

		_health = MaxHealth;

		_worldCenter = GlobalPosition;
		_viewportSize = GetViewportRect().Size;

		_camera.LimitLeft = Mathf.RoundToInt(
			_worldCenter.X - _viewportSize.X / 2);

		_camera.LimitRight = Mathf.RoundToInt(
			_worldCenter.X + _viewportSize.X / 2);

		_camera.LimitTop = Mathf.RoundToInt(
			_worldCenter.Y - _viewportSize.Y / 2);

		_camera.LimitBottom = Mathf.RoundToInt(
			_worldCenter.Y + _viewportSize.Y / 2);

		_camera.Enabled = IsMultiplayerAuthority();

		ConfigurePositionReplication();
		ConfigureHealthReplication();

		ApplyAnimationState();

		GD.Print(
			$"PLAYER READY: {Name} | AUTHORITY: {GetMultiplayerAuthority()} | LOCAL: {IsMultiplayerAuthority()}"
		);
	}

	private void ConfigurePositionReplication()
	{
		_synchronizer = GetNodeOrNull<MultiplayerSynchronizer>(
			"MultiplayerSynchronizer");

		if (_synchronizer == null)
		{
			GD.PushWarning("MultiplayerSynchronizer not found!");
			return;
		}

		SceneReplicationConfig config =
			new SceneReplicationConfig();

		AddReplicatedProperty(config, ".:position");
		AddReplicatedProperty(config, ".:rotation");

		AddReplicatedProperty(config, ".:NetworkMoving");
		AddReplicatedProperty(config, ".:NetworkFlipH");

		_synchronizer.ReplicationConfig = config;

		GD.Print("POSITION AND ANIMATION REPLICATION CONFIGURED");
	}

	private void ConfigureHealthReplication()
	{
		_healthSynchronizer = GetNodeOrNull<MultiplayerSynchronizer>(
			"HealthSynchronizer");

		if (_healthSynchronizer == null)
		{
			_healthSynchronizer = new MultiplayerSynchronizer
			{
				Name = "HealthSynchronizer",
				RootPath = new NodePath("..")
			};

			_healthSynchronizer.SetMultiplayerAuthority(1, true);

			AddChild(_healthSynchronizer);
		}

		SceneReplicationConfig config =
			new SceneReplicationConfig();

		AddReplicatedProperty(config, ".:NetworkHealth");
		AddReplicatedProperty(config, ".:NetworkShield");
		AddReplicatedProperty(config, ".:NetworkDead");

		_healthSynchronizer.ReplicationConfig = config;

		GD.Print("HEALTH REPLICATION CONFIGURED");
	}

	private void AddReplicatedProperty(
		SceneReplicationConfig config,
		string path)
	{
		NodePath nodePath = new NodePath(path);

		config.AddProperty(nodePath);
		config.PropertySetSpawn(nodePath, true);
		config.PropertySetSync(nodePath, true);
	}

	private bool IsServerAuthority()
	{
		return !Multiplayer.HasMultiplayerPeer() ||
			   Multiplayer.IsServer();
	}

	public override void _PhysicsProcess(double delta)
	{
		if (!IsMultiplayerAuthority() || _networkDead)
			return;

		Vector2 direction = Input.GetVector(
			"move_left",
			"move_right",
			"move_up",
            "move_down"
		);

		Velocity = direction * Speed;
		MoveAndSlide();

		for (int i = 0; i < GetSlideCollisionCount(); i++)
		{
			var collision = GetSlideCollision(i);

			if (collision.GetCollider() is RigidBody2D rigidBody)
			{
				rigidBody.ApplyCentralImpulse(
					-collision.GetNormal() * 15f
				);
			}
		}

		if (Input.IsActionJustPressed("test_distance"))
			CheckEnemyDistance();

		if (Input.IsActionJustPressed("test_direction"))
			CheckEnemyDirection();

		if (Input.IsActionJustPressed("test_visibility"))
			CheckEnemyVisibility();

		if (Input.IsActionJustPressed("test_normalized"))
			CheckNormalizedDirection();

		if (Input.IsActionJustPressed("test_angle"))
			CheckEnemyAngle();

		Vector2 halfSize = _viewportSize / 2;

		GlobalPosition = new Vector2(
			Mathf.Clamp(
				GlobalPosition.X,
				_worldCenter.X - halfSize.X + Margin,
				_worldCenter.X + halfSize.X - Margin
			),
			Mathf.Clamp(
				GlobalPosition.Y,
				_worldCenter.Y - halfSize.Y + Margin,
				_worldCenter.Y + halfSize.Y - Margin
			)
		);

		NetworkMoving = direction != Vector2.Zero;

		if (direction.X != 0)
			NetworkFlipH = direction.X > 0;

		ApplyAnimationState();
	}

	private void ApplyAnimationState()
	{
		if (_animatedSprite == null)
			return;

		_animatedSprite.FlipH = _networkFlipH;

		if (_networkDead)
			return;

		if (_networkMoving)
		{
			if (!_animatedSprite.IsPlaying() ||
				_animatedSprite.Animation != "run")
			{
				_animatedSprite.Play("run");
			}
		}
		else
		{
			_animatedSprite.Stop();
			_animatedSprite.Frame = 0;
		}
	}

	public void TakeDamage(int amount)
	{
		if (!IsServerAuthority() || amount <= 0 || _networkDead)
			return;

		int remainingDamage = amount;

		if (_shield > 0)
		{
			int absorbed = Mathf.Min(_shield, remainingDamage);

			NetworkShield = _shield - absorbed;
			remainingDamage -= absorbed;
		}

		NetworkHealth = Mathf.Max(0, _health - remainingDamage);

		GD.Print($"Здоровье: {_health}, Щит: {_shield}");

		if (_health <= 0)
			Die();
	}

	public void Heal(int amount)
	{
		if (!IsServerAuthority() || amount <= 0 || _networkDead)
			return;

		NetworkHealth = Mathf.Min(_health + amount, MaxHealth);

		GD.Print($"Здоровье: {_health}");
	}

	public void AddShield(int amount)
	{
		if (!IsServerAuthority() || amount <= 0 || _networkDead)
			return;

		NetworkShield = Mathf.Clamp(_shield + amount, 0, 100);

		GD.Print($"Щит: {_shield}");
	}

	private void PlayDamageEffects()
	{
		if (_camera != null)
		{
			var shakeTween = CreateTween();

			shakeTween.TweenProperty(
				_camera,
				"offset",
				new Vector2(5, 0),
				0.04f
			);

			shakeTween.TweenProperty(
				_camera,
				"offset",
				new Vector2(-5, 0),
				0.04f
			);

			shakeTween.TweenProperty(
				_camera,
				"offset",
				new Vector2(3, 0),
				0.04f
			);

			shakeTween.TweenProperty(
				_camera,
				"offset",
				Vector2.Zero,
				0.04f
			);
		}

		if (_animatedSprite != null)
		{
			var damageTween = CreateTween();

			damageTween.TweenProperty(
				_animatedSprite,
				"modulate",
				new Color(1f, 0.3f, 0.3f),
				0.08f
			);

			damageTween.TweenProperty(
				_animatedSprite,
				"modulate",
				Colors.White,
				0.15f
			);
		}

		if (_hurtSound != null)
			_hurtSound.Play();
	}

	private void Die()
	{
		if (_networkDead)
			return;

		GD.Print("Игрок погиб!");

		if (IsServerAuthority())
			NetworkDead = true;
	}

	private void HandleDeath()
	{
		if (_deathHandled)
			return;

		_deathHandled = true;

		GD.Print($"PLAYER DIED: {Name}");

		SetPhysicsProcess(false);
		Velocity = Vector2.Zero;

		if (_animatedSprite != null)
			_animatedSprite.Stop();

		var main = GetTree().CurrentScene.GetNodeOrNull<Main>("Main");

		if (main != null)
			main.SetState(GameState.GameOver);
	}

	private void ReloadScene()
	{
		GetTree().ReloadCurrentScene();
	}

	private void CheckEnemyDistance()
	{
		var enemy = GetNodeOrNull<Node2D>("../Cyclops");

		if (enemy == null)
		{
			GD.Print("Циклоп не найден!");
			return;
		}

		float distance = GlobalPosition.DistanceTo(
			enemy.GlobalPosition);

		GD.Print($"Расстояние до Циклопа: {distance:F2}");
	}

	private void CheckEnemyDirection()
	{
		var enemy = GetNodeOrNull<Node2D>("../Cyclops");

		if (enemy == null)
		{
			GD.Print("Циклоп не найден!");
			return;
		}

		Vector2 toEnemy = (
			enemy.GlobalPosition - GlobalPosition
		).Normalized();

		Vector2 forward = _animatedSprite.FlipH
			? Vector2.Right
			: Vector2.Left;

		float dot = forward.Dot(toEnemy);

		GD.Print($"Dot Product: {dot:F2}");

		if (dot > 0)
			GD.Print("Циклоп перед игроком!");
		else
			GD.Print("Циклоп позади игрока!");
	}

	private void CheckEnemyVisibility()
	{
		var enemy = GetNodeOrNull<Node2D>("../Cyclops");

		if (enemy == null)
		{
			GD.Print("Циклоп не найден!");
			return;
		}

		Vector2 targetPosition = _enemyRay.ToLocal(
			enemy.GlobalPosition);

		_enemyRay.TargetPosition = targetPosition;
		_enemyRay.ForceRaycastUpdate();

		if (_enemyRay.IsColliding())
		{
			GD.Print("Луч столкнулся с: ",
				_enemyRay.GetCollider().GetType());

			if (_enemyRay.GetCollider() == enemy)
				GD.Print("Циклоп виден!");
			else
				GD.Print("Циклоп закрыт препятствием!");
		}
		else
		{
			GD.Print("Препятствий на пути нет!");
		}
	}

	private void CheckNormalizedDirection()
	{
		var enemy = GetNodeOrNull<Node2D>("../Cyclops");

		if (enemy == null)
			return;

		Vector2 direction = (
			enemy.GlobalPosition - GlobalPosition
		).Normalized();

		GD.Print($"Direction: {direction}");
		GD.Print($"Vector Length: {direction.Length():F2}");
	}

	private void CheckEnemyAngle()
	{
		var enemy = GetNodeOrNull<Node2D>("../Cyclops");

		if (enemy == null)
			return;

		Vector2 direction = (
			enemy.GlobalPosition - GlobalPosition
		).Normalized();

		float angle = Mathf.RadToDeg(
			Vector2.Right.AngleTo(direction));

		GD.Print($"Угол до Циклопа: {angle:F2} градусов");
	}
}
