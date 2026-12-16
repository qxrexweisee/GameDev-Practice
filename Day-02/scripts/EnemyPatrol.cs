using Godot;

public partial class EnemyPatrol : PathFollow2D
{
	[Export] public float Speed { get; set; } = 50f;

	private int _direction = 1;

	public override void _Process(double delta)
	{
		Progress += Speed * (float)delta * _direction;

		if (ProgressRatio >= 1.0f)
			_direction = -1;
		else if (ProgressRatio <= 0.0f)
			_direction = 1;
	}
}
