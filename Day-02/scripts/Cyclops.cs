using Godot;

public partial class Cyclops : CharacterBody2D
{
	[Export] public int Damage = 10;

	private Area2D _attackZone;

	public override void _Ready()
	{
		_attackZone = GetNode<Area2D>("AttackZone");
		_attackZone.BodyEntered += OnBodyEntered;
	}

	private void OnBodyEntered(Node2D body)
	{
		if (body.IsInGroup("player") && body is Player player)
		{
			player.TakeDamage(Damage);
			GD.Print("Циклоп атаковал игрока!");
		}
	}
}
