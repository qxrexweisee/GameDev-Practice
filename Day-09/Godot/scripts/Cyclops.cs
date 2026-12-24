
using Godot;

public partial class Cyclops : CharacterBody2D
{
	public enum EnemyState
	{
		Patrol,
		Attack
	}

	[Export] public int Damage = 10;

	private Area2D _attackZone;

	private EnemyState _currentState = EnemyState.Patrol;

	public override void _Ready()
	{
		_attackZone = GetNode<Area2D>("AttackZone");

		_attackZone.BodyEntered += OnBodyEntered;
		_attackZone.BodyExited += OnBodyExited;

		GD.Print("Циклоп: состояние Patrol");
	}

	private void OnBodyEntered(Node2D body)
	{
		// Only the server processes enemy attacks.
		if (Multiplayer.HasMultiplayerPeer() &&
			!Multiplayer.IsServer())
			return;

		if (body is Player player && body.IsInGroup("player"))
		{
			ChangeState(EnemyState.Attack);

			player.TakeDamage(Damage);

			GD.Print("Циклоп атаковал игрока!");
		}
	}

	private void OnBodyExited(Node2D body)
	{
		if (Multiplayer.HasMultiplayerPeer() &&
			!Multiplayer.IsServer())
			return;

		if (body is Player)
		{
			ChangeState(EnemyState.Patrol);
		}
	}

	private void ChangeState(EnemyState newState)
	{
		if (_currentState == newState)
			return;

		_currentState = newState;

		switch (_currentState)
		{
			case EnemyState.Patrol:
				GD.Print("Циклоп: состояние Patrol");
				break;

			case EnemyState.Attack:
				GD.Print("Циклоп: состояние Attack");
				break;
		}
	}

	public override void _ExitTree()
	{
		if (_attackZone != null)
		{
			_attackZone.BodyEntered -= OnBodyEntered;
			_attackZone.BodyExited -= OnBodyExited;
		}
	}
}
