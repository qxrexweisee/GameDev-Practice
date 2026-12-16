
using Godot;

public partial class PickupItem : Area2D
{
	public enum ItemType
{
	Coin,
	Potion,
	Shield
}

	[Export]
	public ItemType Type { get; set; } = ItemType.Potion;

	[Export]
	public int Amount { get; set; } = 20;

	public override void _Ready()
	{
		BodyEntered += OnBodyEntered;
		FloatLoop();
	}

	private void OnBodyEntered(Node2D body)
	{
		if (body is not Player player)
			return;

		if (!player.IsInGroup("player"))
			return;

		switch (Type)
		{
			case ItemType.Coin:
				GD.Print("Монета подобрана!");
				break;

			case ItemType.Potion:
				player.Heal(Amount);
				GD.Print("Зелье подобрано!");
				break;
				
			case ItemType.Shield:
				player.AddShield(10);
				GD.Print("Щит подобран!");
				break;
		}

		QueueFree();
	}
	
	private async void FloatLoop()
{
	while (true)
	{
		var up = CreateTween();
		up.TweenProperty(
			this,
			"position:y",
			Position.Y - 5f,
			0.5f
		);

		await ToSignal(up, Tween.SignalName.Finished);

		var down = CreateTween();
		down.TweenProperty(
			this,
			"position:y",
			Position.Y + 5f,
			0.5f
		);

		await ToSignal(down, Tween.SignalName.Finished);
	}
}
private async void AnimateAndRemove()
{
	var tween = CreateTween();

	tween.TweenProperty(
		this,
		"modulate:a",
		0.0f,
		0.5f
	);

	await ToSignal(tween, Tween.SignalName.Finished);

	QueueFree();
}
}
