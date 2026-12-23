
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

	private bool _collected = false;
	private bool _floating = true;

	private PickupPool _pool;
	private Tween _floatTween;
	private Vector2 _startPosition;

	public override void _Ready()
	{
		_pool = GetParent() as PickupPool;

		_startPosition = Position;

		BodyEntered += OnBodyEntered;

		FloatLoop();
	}

	private void OnBodyEntered(Node2D body)
	{
		if (_collected)
			return;

		if (body is not Player player)
			return;

		if (!player.IsInGroup("player"))
			return;

		_collected = true;

		SetDeferred("monitoring", false);

		switch (Type)
		{
			case ItemType.Coin:
				GD.Print("Монета подобрана!");
				break;

			case ItemType.Potion:
				player.Heal(Amount);
				GD.Print("Зелье здоровья подобрано!");
				break;

			case ItemType.Shield:
				player.AddShield(10);
				GD.Print("Зелье брони подобрано!");
				break;
		}

		if (_pool != null)
		{
			_pool.ReturnItem(this);
		}
		else
		{
			HideItem();
		}
	}

	private async void FloatLoop()
	{
		while (_floating && IsInsideTree())
		{
			_floatTween = CreateTween();

			_floatTween.TweenProperty(
				this,
				"position",
				_startPosition + new Vector2(0, -5),
				0.5f
			);

			await ToSignal(
				_floatTween,
				Tween.SignalName.Finished
			);

			if (!_floating || !IsInsideTree())
				break;

			_floatTween = CreateTween();

			_floatTween.TweenProperty(
				this,
				"position",
				_startPosition,
				0.5f
			);

			await ToSignal(
				_floatTween,
				Tween.SignalName.Finished
			);
		}
	}

	public void HideItem()
	{
		_floating = false;

		_floatTween?.Kill();

		Hide();

		SetDeferred("monitoring", false);
		SetDeferred("monitorable", false);

		GD.Print($"{Name} помещён в Object Pool");
	}

	public void SetPool(PickupPool pool)
	{
		_pool = pool;
	}
}
