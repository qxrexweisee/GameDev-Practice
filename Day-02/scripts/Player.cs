
using Godot;

public partial class Player : CharacterBody2D
{
	[Export]
	public int MaxHealth { get; set; } = 100;

	private int _health;

	public int Health => _health;
	public float Speed = 300f;

	private AnimatedSprite2D _animatedSprite;
	private Camera2D _camera;

	private Vector2 _worldCenter;
	private Vector2 _viewportSize;

	private const float Margin = 32f;

	public override void _Ready()
	{
		_animatedSprite = GetNode<AnimatedSprite2D>("AnimatedSprite2D");
		_camera = GetNode<Camera2D>("Camera2D");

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
	_health -= amount;

	GD.Print($"Здоровье: {_health}");

	if (_health <= 0)
		Die();
}


private void Die()
{
	GD.Print("Игрок погиб!");
	CallDeferred(nameof(ReloadScene));
}

private void ReloadScene()
{
	GetTree().ReloadCurrentScene();
}

}
