
using Godot;
using System;

public partial class Player : CharacterBody2D
{
	[Export]
	public int MaxHealth { get; set; } = 100;

	private int _health;
	private int _shield = 0;

	public int Shield => _shield;
	public int Health => _health;
	public float Speed = 300f;

	public event Action<int, int> ShieldChanged;
	public event Action<int, int> HealthChanged;

	private AnimatedSprite2D _animatedSprite;
	private Camera2D _camera;
	private RayCast2D _enemyRay;
	
	private AudioStreamPlayer _hurtSound;

	private Vector2 _worldCenter;
	private Vector2 _viewportSize;

	private const float Margin = 32f;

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
	}

	public override void _PhysicsProcess(double delta)
	{
		Vector2 direction = Input.GetVector(
			"move_left",
			"move_right",
			"move_up",
            "move_down"
		);

		Velocity = direction * Speed;
		MoveAndSlide();

		// Обработка столкновений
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

		// Проверка расстояния по нажатию F
		if (Input.IsActionJustPressed("test_distance"))
		{
			GD.Print("Кнопка F нажата!");
			CheckEnemyDistance();
		}
		
		if (Input.IsActionJustPressed("test_direction"))
		{
			CheckEnemyDirection();
		}
		
		if (Input.IsActionJustPressed("test_visibility"))
		{
			CheckEnemyVisibility();
		} 
		
		if (Input.IsActionJustPressed("test_normalized"))
		{
			CheckNormalizedDirection();
		}
		
		if (Input.IsActionJustPressed("test_angle"))
		{
			CheckEnemyAngle();
		}
		

		// Ограничение движения игрока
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

		// Анимация движения
		if (direction != Vector2.Zero)
		{
			if (!_animatedSprite.IsPlaying())
				_animatedSprite.Play("run");

			if (direction.X != 0)
				_animatedSprite.FlipH = direction.X > 0;
		}
		else
		{
			_animatedSprite.Stop();
			_animatedSprite.Frame = 0;
		}
	}

	public void TakeDamage(int amount)
	{
		int remainingDamage = amount;

		if (_shield > 0)
		{
			int absorbed = Mathf.Min(_shield, remainingDamage);

			_shield -= absorbed;
			remainingDamage -= absorbed;

			ShieldChanged?.Invoke(_shield, 100);
		}

		_health -= remainingDamage;
		_health = Mathf.Max(0, _health);

		HealthChanged?.Invoke(_health, MaxHealth);

		// Тряска камеры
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

		// Покраснение при получении урона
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

		// Звук получения урона
		if (_hurtSound != null)
			_hurtSound.Play();

		GD.Print($"Здоровье: {_health}, Щит: {_shield}");

		if (_health <= 0)
			Die();
	}

	public void Heal(int amount)
	{
		_health = Mathf.Min(_health + amount, MaxHealth);

		HealthChanged?.Invoke(_health, MaxHealth);

		GD.Print($"Здоровье: {_health}");
	}

	public void AddShield(int amount)
	{
		_shield = Mathf.Clamp(_shield + amount, 0, 100);

		ShieldChanged?.Invoke(_shield, 100);

		GD.Print($"Щит: {_shield}");
	}

	private void Die()
	{
		GD.Print("Игрок погиб!");

		var main = GetTree().CurrentScene.GetNode<Main>("Main");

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
			enemy.GlobalPosition
		);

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
			enemy.GlobalPosition
		);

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
			Vector2.Right.AngleTo(direction)
		);

		GD.Print($"Угол до Циклопа: {angle:F2} градусов");
	}
	
}
